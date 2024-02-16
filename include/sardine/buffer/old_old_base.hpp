#pragma once

#include <sardine/type.hpp>
#include <sardine/context.hpp>

#include <sardine/json.hpp>

#include <emu/span.hpp>
#include <emu/mdspan.hpp>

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

namespace detail
{

    template<typename T>
    struct adaptor_type {
        using type = T;

        using return_type = type&;
        using impl_type = emu::mdspan_0d<T>;

        static return_type convert(impl_type m) {
            return m(); // rank 0 span take no indexes
        }
    };


    template<typename T, std::size_t Extent>
    struct adaptor_type< std::span<T, Extent> > {
        using type = std::span<T, Extent>;

        using return_type = type;
        using impl_type = emu::mdspan_1d<T>;

        static return_type convert(impl_type m) {
            return {m.data_handle(), m.size()};
        }
    };

    template <typename T, typename Extents, typename LayoutPolicy, typename AccessorPolicy>
    struct adaptor_type< emu::mdspan<T, Extents, LayoutPolicy, AccessorPolicy> > {
        using type = emu::mdspan<T, Extents, LayoutPolicy, AccessorPolicy>;

        using return_type = type;
        using impl_type = type;

        static return_type convert(impl_type m) {
            return m;
        }
    };

    // template <typename T>
    // struct adaptor_type {
    //     using requested_type = T;
    //     using return_type = T&;
    //     using view_type = T&;
    // };


    // template <cpts::view T>
    // struct adaptor_type<T> {
    //     using requested_type = std::span<typename T::element_type>;
    //     using return_type = T;
    //     using view_type = T;
    // };

} // namespace detail

    template<typename T>
    using return_type = typename detail::adaptor_type<T>::return_type;
    // template<typename T>
    // using view_type = typename detail::adaptor_type<T>::view_type;




    template <typename T, typename Ctx>
    struct producer;

    template<typename T>
    struct producer<T, host_ctx>
    {

        using adaptor = sardine::detail::adaptor_type<T>;

        using return_type = typename adaptor::return_type;
        using impl_type   = typename adaptor::impl_type;

        struct interface
        {
            virtual ~interface() = default;

            virtual impl_type view() = 0;
            virtual void      send(host_ctx&) = 0;
            virtual void      revert() = 0;
        };

        std::shared_ptr<interface> impl;

        return_type view() const {
            return adaptor::convert(impl->view());
        }

        void send(host_ctx& ctx) { impl->send(ctx); }
        void revert() { impl->revert(); }


        template<typename Impl>
        static auto create(Impl&& impl) {

            struct facade : interface {
                Impl impl;

                facade(Impl impl): impl(std::move(impl)) {}

                virtual impl_type view()         override { return impl.view(); }
                virtual void send(host_ctx& ctx) override { impl.send(ctx); }
                virtual void revert()            override { impl.revert(); }
            };

            return producer{std::make_shared< facade< Impl > >(EMU_FWD(impl))};
        }

        static auto open(url_view u, map_t parameter = map_t()) -> result<producer>;
        static auto open(json_t, map_t parameter = map_t()) -> result<producer>;

    };


    template <typename T, typename Ctx>
    struct consumer;

    template<typename T>
    struct consumer<T, host_ctx>
    {
        using view_type = sardine::view_type<T>;

        struct interface
        {
            virtual ~interface() = default;

            virtual view_type view() = 0;
            virtual void recv(host_ctx&) = 0;
            virtual void revert() = 0;
        };


        std::shared_ptr<interface> impl;

        view_type view() const {
            return impl->view();
        }

        void recv(host_ctx& ctx) { impl->recv(ctx); }
        void revert() { impl->revert(); }


        template<typename Impl>
        static auto create(Impl&& impl) {

            struct facade : interface {
                Impl impl;

                facade(Impl impl): impl(std::move(impl)) {}

                virtual view_type view()         override { return impl.view(); }
                virtual void recv(host_ctx& ctx) override { impl.recv(ctx); }
                virtual void revert()            override { impl.revert(); }
            };

            return consumer{std::make_shared< facade< Impl > >(EMU_FWD(impl))};
        }

        static auto open(url_view u, map_t parameter = map_t()) -> result<consumer>;
        static auto open(json_t, map_t parameter = map_t()) -> result<consumer>;
    };



    // template<typename T>
    // struct box
    // {

    //     struct interface
    //     {
    //         virtual ~interface() = default;

    //         virtual T init() = 0;
    //         virtual void send(const T&) = 0;
    //         virtual void recv(T&) = 0;
    //     };

    //     template<typename Impl>
    //     struct facade : interface {
    //         Impl impl;

    //         facade(Impl impl): impl(std::move(impl)) {}

    //         T    init()           override { return impl.init(); }
    //         void send(const T& t) override { impl.send(t); }
    //         void recv(T& t)       override { impl.recv(t); }
    //     };


    //     std::shared_ptr<interface> impl;
    //     T value;

    //     void send() {
    //         impl->send(value);
    //     }

    //     return_type<T> recv() {
    //         impl->recv(value);
    //         return value;
    //     }

    // };

} // namespace sardine
