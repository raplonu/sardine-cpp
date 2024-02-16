#pragma once

namespace sardine::managed
{

    // template<typename T>
    // using requested_type = typename sardine::detail::adaptor_type<T>::return_type;

namespace detail
{

    // template<sardine::cpts::mdview MD>
    // struct adaptor_type {
    //     using span_type = std::span<typename MD::value_type,
    // };

    template<typename T>
    struct adaptor {

        using impl_type = typename from_region_type<T>;

        impl_type shm_value;

        adaptor(impl_type value)
            : shm_value(value)
        {}

        auto view() {
            return std::span{&shm_value, 1};
        }
    };

    template<typename T>
    struct adaptor< std::span<T> > {

        using impl_type = typename from_region_type< std::span<T> >;

        impl_type shm_value;

        adaptor(value_type& value)
            : shm_value(value)
        {}

        auto view() {
            return shm_value;
        }
    };

} // namespace detail


    template<typename T>
    struct producer_consumer
    {

        using adaptor = sardine::detail::adaptor<T>;



        using return_type = sardine::return_type<T>;

        adaptor impl;

        return_type view() {

        }

        void send(host_ctx&) { }

        void send(host_ctx&) { }

        void revert() { }

    };


    template<typename T>
    struct box
    {

        detail::adaptor<T> value_adaptor;

        T init() {
            return value_adaptor.init();
        }

        void send(const T& t) {
            value_adaptor.send(t);
        }

        void recv(T& t) {
            value_adaptor.recv(t);
        }
    };


    template<typename T>
    struct factory : sardine::factory<T>::interface
    {
        // using view_type   = sardine::view_type<T>;
        using shm_type    = from_region_type<view_type>;
        using requested_type = requested_type<T>;

        shm_type data;
        map_t parameter; // try to avoid copy

        factory(shm_type data, map_t parameter)
            : data(std::move(data))
            , parameter(std::move(parameter))
        {}

        using value_t = sardine::box<T>;

        result<value_t> create_box() override {

            return value_t::create(box<view_type>(data), parameter);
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
            return from_url<requested_type>(u)
                .map([&](auto&& res) {
                    fmt::print("managed found {}\n", type_name_v<decltype(res)>);
                    return factory_t{std::make_shared<factory>(EMU_FWD(res), parameter)};
                }
            );

        }

    };


} // namespace sardine::managed
