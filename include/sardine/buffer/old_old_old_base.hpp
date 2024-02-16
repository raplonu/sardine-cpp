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

    template <typename T>
    struct adaptor_type {
        using view_type = std::span<T>;
        using requested_type = T;
        using return_type = T&;
    };


    template <cpts::view T>
    struct adaptor_type<T> {
        using view_type = std::span<typename T::element_type>;
        using requested_type = std::span<typename T::element_type>;
        using return_type = T;
    };

} // namespace detail

    // convert T, span and mdspan into span.
    template<typename T>
    using view_type = typename detail::adaptor_type<T>::view_type;

    template<typename T>
    using requested_type = typename detail::adaptor_type<T>::requested_type;

    template<typename T>
    using return_type = typename detail::adaptor_type<T>::return_type;

    template<typename T>
    struct value
    {
        using view_type   = sardine::view_type<T>;
        // if view, return it, else return a ref.
        using return_type = std::conditional_t<cpts::view<T>, T, emu::add_lref<T>>;

        struct interface
        {
            virtual ~interface() = default;

            virtual view_type init() = 0;
            virtual void send() = 0;
            virtual void recv() = 0;
        };

        std::shared_ptr<interface> impl;
        view_type data;

        value(std::shared_ptr<interface> i)
            : impl(std::move(i))
            , data(impl->init())
        {}

        return_type view() const {
            if constexpr (cpts::view<T>)
                return data;
            else
                return data.front();
        }

        return_type operator*() const {
            return view();
        }

        void send() {
            impl->send();
        }

        // template<typename TT>
        // void send(TT&& new_data) const {
        //     view() = EMU_FWD(new_data);
        //     impl->send();
        // }

        return_type recv() const {
            impl->recv();
            return view();
        }

        template<typename Impl>
        struct facade : interface {
            Impl impl;

            facade(Impl impl): impl(std::move(impl)) {}

            view_type init() override { return impl.init(); }
            void      send() override { impl.send(); }
            void      recv() override { impl.recv(); }
        };

        template<typename Impl>
        static auto adapt_if_mdspan(Impl&& impl, map_t parameter) {
            if constexpr (emu::cpts::mdspan<T>) {
                using md_adaptor = sardine::mdspan_value_adaptor<T, Impl>;

                return value{std::make_shared< facade< md_adaptor > >(md_adaptor{EMU_FWD(impl), std::move(parameter)})};

            } else
                return value{std::make_shared< facade< Impl > >(EMU_FWD(impl))};
        }

        template<typename Impl>
        static auto create(Impl&& impl, map_t parameter) {
            return adapt_if_mdspan(EMU_FWD(impl), parameter);
        }

        static auto open(url_view u, map_t parameter = map_t()) -> result<value>;
        static auto open(json_t, map_t parameter = map_t()) -> result<value>;

    };

    template <typename T, typename Ctx>
    struct producer;

    template<typename T>
    struct producer<T, host_ctx>
    {

        using view_type   = sardine::view_type<T>;
        using return_type = std::conditional_t<cpts::view<T>, T, emu::add_lref<T>>;

        struct interface
        {
            virtual ~interface() = default;

            virtual view_type view() = 0;
            virtual void      send(host_ctx&) = 0;
            virtual void      revert() = 0;
        };

        std::shared_ptr<interface> impl;

        return_type view() const {
            if constexpr (cpts::view<T>)
                return impl->view();
            else
                return impl->view().front();
        }

        void send(host_ctx& ctx) { impl->send(ctx); }
        void revert() { impl->revert(); }

        template<typename Impl>
        struct facade : interface {
            Impl impl;

            facade(Impl impl): impl(std::move(impl)) {}

            virtual view_type view()         override { return impl.view(); }
            virtual void send(host_ctx& ctx) override { impl.send(ctx); }
            virtual void revert()            override { impl.revert(); }
        };


        template<typename Impl>
        static auto adapt_if_mdspan(Impl&& impl, map_t parameter) -> producer {
            if constexpr (emu::cpts::mdspan<T>) {
                using md_adaptor = mdspan_producer_consumer_adaptor<T, host_ctx, Impl>;

                return producer{std::make_shared< facade< md_adaptor > >(md_adaptor{EMU_FWD(impl), std::move(parameter)})};
            } else {
                return producer{std::make_shared< facade< Impl > >(EMU_FWD(impl))};
            }
        }

        template<typename Impl>
        static auto create(Impl&& impl, map_t parameter) {
            if (parameter->contains("buffer")) {
                auto buffer = buffer_producer_adaptor<T, host_ctx, Impl>{std::move(impl), parameter["buffer"]};

                return adapt_if_mdspan(std::move(buffer), parameter);
            } else
                return adapt_if_mdspan(EMU_FWD(impl), parameter);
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
        using return_type = std::conditional_t<cpts::view<T>, T, emu::add_lref<T>>;

        struct interface
        {
            virtual ~interface() = default;

            virtual view_type view() = 0;
            virtual void recv(host_ctx&) = 0;
            virtual void revert() = 0;
        };


        std::shared_ptr<interface> impl;

        return_type view() const {
            if constexpr (cpts::view<T>)
                return impl->view();
            else
                return impl->view().front();
        }

        void recv(host_ctx& ctx) { impl->recv(ctx); }
        void revert() { impl->revert(); }

        template<typename Impl>
        struct facade : interface {
            Impl impl;

            facade(Impl impl): impl(std::move(impl)) {}

            virtual view_type view()         override { return impl.view(); }
            virtual void recv(host_ctx& ctx) override { impl.recv(ctx); }
            virtual void revert()            override { impl.revert(); }
        };

        template<typename Impl>
        static auto adapt_if_mdspan(Impl&& impl, map_t parameter) -> consumer {
            if constexpr (emu::cpts::mdspan<T>) {
                using md_adaptor = mdspan_producer_consumer_adaptor<T, host_ctx, Impl>;

                return consumer{std::make_shared< facade< md_adaptor > >(md_adaptor{EMU_FWD(impl), std::move(parameter)})};
            } else {
                return consumer{std::make_shared< facade< Impl > >(EMU_FWD(impl))};
            }
        }

        template<typename Impl>
        static auto create(Impl&& impl, map_t parameter) {
            if (parameter->contains("buffer")) {
                auto buffer = buffer_consumer_adaptor<T, host_ctx, Impl>{std::move(impl), parameter["buffer"]};

                return adapt_if_mdspan(std::move(buffer), parameter);
            } else
                return adapt_if_mdspan(EMU_FWD(impl), parameter);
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

            virtual result<value<T>> create_value() = 0;

            virtual result<producer<T, host_ctx>> create_producer() = 0;
            virtual result<consumer<T, host_ctx>> create_consumer() = 0;

        };

        std::shared_ptr<interface> impl;

        static auto create(url_view u, map_t parameter = map_t()) -> result<factory>;
        static auto create(json_t j, map_t parameter = map_t()) -> result<factory>;

        result<value<T>> create_value() {
            return impl->create_value();
        }

        result<producer<T, host_ctx>> create_producer() {
            return impl->create_producer();
        }

        result<consumer<T, host_ctx>> create_consumer() {
            return impl->create_consumer();
        }

    };

} // namespace sardine

JSONCONS_ENUM_TRAITS(sardine::index::next_policy, last, next)
