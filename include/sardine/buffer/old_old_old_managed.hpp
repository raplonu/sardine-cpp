#pragma once

#include <sardine/buffer/base.hpp>
#include <sardine/buffer/adaptor.hpp>

#include <sardine/managed.hpp>

#include <vector>

namespace sardine::managed
{

namespace detail
{

    template<typename T>
    struct adaptor {

        using value_type = emu::rm_ref<T>;

        value_type local_value;

        adaptor(value_type& data)
            : local_value(data)
        {}

        void send(value_type& shm_value) {
            shm_value = local_value;
        }

        void recv(const value_type& shm_value) {
            local_value = shm_value;
        }

        std::span<value_type> view() {
            return std::span{&local_value, 1};
        }
    };

    template<typename T>
    struct adaptor< std::span<T> > {

        using value_type = typename std::span<T>::value_type;

        std::vector<value_type> local_value;

        adaptor(std::span<T> data)
            : local_value(data.begin(), data.end())
        {}

        void send(std::span<T> shm_value) {
            std::ranges::copy(local_value, shm_value.begin());
        }

        void recv(std::span<const T> shm_value) {
            std::ranges::copy(shm_value, local_value.begin());
        }

        //
        std::span<value_type> view() {
            return local_value;
        }
    };

} // namespace detail

    template<typename T>
    struct value {

        using shm_type    = from_region_type<T>;

        shm_type shm_value;
        detail::adaptor<shm_type> local_value;

        value(shm_type data)
            : shm_value(std::move(data))
            , local_value(shm_value)
        {}

        auto init() {
            return local_value.view();
         }

        void send() { local_value.send(shm_value); }

        void recv() { local_value.recv(shm_value); }
    };

    template<typename T>
    struct producer_consumer {

        using shm_type = from_region_type<T>;

        shm_type data;

        producer_consumer(shm_type data)
            : data(std::move(data))
        {}

        auto view() {
            if constexpr ( cpts::view<T> )
                return data;
            else
                return std::span{&data, 1};
        }

        void send(host_ctx&) { }
        void recv(host_ctx&) { }
        void revert()        { }
    };

    template<typename T>
    struct factory : sardine::factory<T>::interface
    {
        using view_type   = sardine::view_type<T>;
        using shm_type    = from_region_type<view_type>;

        shm_type data;
        map_t parameter; // try to avoid copy

        factory(shm_type data, map_t parameter)
            : data(std::move(data))
            , parameter(std::move(parameter))
        {}

        using value_t = sardine::value<T>;

        result<value_t> create_value() override {

            return value_t::create(value<view_type>(data), parameter);
        }

        using producer_t = sardine::producer<T, host_ctx>;

        result<producer_t> create_producer() override {
            auto impl = producer_consumer<view_type>{std::move(data)};

            return producer_t::create(std::move(impl), parameter);
        }

        using consumer_t = sardine::consumer<T, host_ctx>;

        result<consumer_t> create_consumer() override {
            auto impl = producer_consumer<view_type>{std::move(data)};

            return consumer_t::create(std::move(impl), parameter);
        }

        using factory_t = sardine::factory<T>;

        static result<factory_t> create(url_view u, map_t parameter) {
            return from_url<view_type>(u)
                .map([&](auto&& res) {
                    fmt::print("managed found {}\n", type_name_v<decltype(res)>);
                    return factory_t{std::make_shared<factory>(EMU_FWD(res), parameter)};
                }
            );

        }

    };

} // namespace sardine::managed
