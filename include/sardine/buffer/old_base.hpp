#pragma once

#include <sardine/type.hpp>
#include <sardine/context.hpp>

#include <sardine/json.hpp>

#include <emu/span.hpp>
#include <emu/mdspan.hpp>
#include <emu/info.hpp>

#include <concepts>
#include <memory>
#include <vector>
#include <span>

namespace sardine
{

    using map_t = json_t;

namespace cpts
{

    template<typename T>
    concept view = emu::cpts::span<T>
                or emu::cpts::mdspan<T>
                or emu::cuda::cpts::span<T>
                or emu::cuda::cpts::mdspan<T>;

    template<typename T>
    concept mdview = emu::cpts::mdspan<T>
                  or emu::cuda::cpts::mdspan<T>;

} // namespace cpts


namespace buffer
{

namespace detail
{

    template <typename T>
    struct adaptor_type {
        // using view_type = std::span<T>;
        // using requested_type = T;
        using return_type = T&;
    };

    template <cpts::view T>
    struct adaptor_type<T> {
        // using view_type = T;
        // using requested_type = T;
        using return_type = T;
    };

} // namespace detail

    template <typename T>
    using return_type = typename detail::adaptor_type<T>::return_type;

} // namespace buffer


    template<typename T>
    struct box
    {
        struct interface
        {
            virtual ~interface() = default;

            virtual T    init() = 0;
            virtual void send(const T& value) = 0;
            virtual void recv(      T& value) = 0;
        };

        std::shared_ptr<interface> impl;
        T value;

        box(std::shared_ptr<interface> impl)
            : impl(std::move(impl))
            , value(this->impl->init())
        {}

        void send() { impl->send(value); }
        void recv() { impl->recv(value); }

        template<typename Impl>
        static auto create(Impl impl) {

            struct facade : interface {
                Impl impl;

                facade(Impl impl): impl(std::move(impl)) {}

                T    init() override { return impl.init(); }
                void send(const T& value) override { impl.send(value); }
                void recv(      T& value) override { impl.recv(value); }
            };

            return box{std::make_shared< facade >(std::move(impl))};
        }

        static auto open(url_view u, map_t parameter = map_t()) -> result<box>;
        static auto open(json_t, map_t parameter = map_t()) -> result<box>;
    };

    template <typename T, typename Ctx>
    struct producer;

    template<typename T>
    struct producer<T, host_ctx>
    {

        using return_type = sardine::buffer::return_type<T>;

        struct interface
        {
            virtual ~interface() = default;

            virtual return_type view() = 0;
            virtual void        send(host_ctx&) = 0;
            virtual void        revert() = 0;
        };

        std::shared_ptr<interface> impl;

        return_type view() const {
            return impl->view();
        }

        void send(host_ctx& ctx) { impl->send(ctx); }
        void revert() { impl->revert(); }


        template<typename Impl>
        static auto create(Impl impl) {

            struct facade : interface {
                Impl impl;

                facade(Impl impl): impl(std::move(impl)) {}

                return_type view()       override { return impl.view(); }
                void send(host_ctx& ctx) override { impl.send(ctx); }
                void revert()            override { impl.revert(); }
            };

            return producer{std::make_shared< facade >(std::move(impl))};
        }

        static auto open(url_view u, map_t parameter = map_t()) -> result<producer>;
        static auto open(json_t, map_t parameter = map_t()) -> result<producer>;

    };


    template <typename T, typename Ctx>
    struct consumer;

    template<typename T>
    struct consumer<T, host_ctx>
    {
        using return_type = sardine::buffer::return_type<T>;

        struct interface
        {
            virtual ~interface() = default;

            virtual return_type view() = 0;
            virtual void recv(host_ctx&) = 0;
            virtual void revert() = 0;
        };


        std::shared_ptr<interface> impl;

        return_type view() const {
            return impl->view();
        }

        void recv(host_ctx& ctx) { impl->recv(ctx); }
        void revert() { impl->revert(); }


        template<typename Impl>
        static auto create(Impl impl) {

            struct facade : interface {
                Impl impl;

                facade(Impl impl): impl(std::move(impl)) {}

                return_type view()         override { return impl.view(); }
                void recv(host_ctx& ctx) override { impl.recv(ctx); }
                void revert()            override { impl.revert(); }
            };

            return consumer{std::make_shared< facade >(std::move(impl))};
        }

        static auto open(url_view u, map_t parameter = map_t()) -> result<consumer>;
        static auto open(json_t, map_t parameter = map_t()) -> result<consumer>;
    };

    template<typename T>
    struct factory
    {

        struct interface
        {
            virtual ~interface() = default;

            virtual result<box<T>> create_box() = 0;

            virtual result<producer<T, host_ctx>> create_producer() = 0;
            virtual result<consumer<T, host_ctx>> create_consumer() = 0;

        };

        std::shared_ptr<interface> impl;

        static auto create(url_view u, map_t parameter = map_t()) -> result<factory>;
        static auto create(json_t j, map_t parameter = map_t()) -> result<factory>;

        result<box<T>> create_box() {
            return impl->create_box();
        }

        result<producer<T, host_ctx>> create_producer() {
            return impl->create_producer();
        }

        result<consumer<T, host_ctx>> create_consumer() {
            return impl->create_consumer();
        }

    };

} // namespace sardine