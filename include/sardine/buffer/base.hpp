#pragma once

#include <sardine/type.hpp>
#include <sardine/url.hpp>
#include <sardine/context.hpp>
#include <sardine/view_mapper.hpp>
#include <sardine/buffer/utility.hpp>
#include <sardine/buffer/interface.hpp>
#include <sardine/buffer/view_mapper_base.hpp>

#include <sardine/location/adaptor.hpp>

#include <emu/concepts.hpp>

#include <cstddef>

namespace sardine
{

    template<typename T, typename Ctx>
    struct box : buffer::interface_base< T, box< T, Ctx > >
    {
        using base_t = buffer::interface_base< T, box >;
        using base_t::view_mapper_t;
        using base_t::view_mapper;

        using interface_t = buffer::interface_type<T>;

        buffer::s_producer<Ctx> prod_impl;
        buffer::s_consumer<Ctx> cons_impl;

        // storage may be empty if the T is not a view.
        [[no_unique_address]] buffer::storage<T> storage;
        T value;


        box(interface_t view);

        box( sardine::view_mapper<T> a, buffer::s_producer<Ctx> p_impl, buffer::s_consumer<Ctx> c_impl )
            : base_t(move(a))
            , prod_impl(move(p_impl))
            // , prod_location(prod_impl->bytes())
            , cons_impl(move(c_impl))
            // , cons_location(cons_impl->bytes())
            , storage(cons_impl->bytes())
            , value(storage.init(this->convert(cons_impl->bytes())))
        {}

        void send(Ctx& ctx) {
            // TODO: move the copy out of the accessor and add the Ctx as a parameter.
            buffer::copy(value, this->source_convert(prod_impl->bytes()), ctx);
            prod_impl->send(ctx);
        }
        void recv(Ctx& ctx) {
            cons_impl->recv(ctx);
            buffer::copy(this->source_convert(cons_impl->bytes()), value, ctx);
        }

        void revert(Ctx& ctx) {
            prod_impl->revert(ctx);
            cons_impl->revert(ctx);
        }

        sardine::url url() const {
            auto u = cons_impl->url();
            this->update_url(u);
            return u;
        }

        template<typename NT>
        auto clone_with_new_view_mapper(sardine::view_mapper<NT> new_accessor) const -> box<NT, Ctx> {
            return box<NT, Ctx>( new_accessor, prod_impl, cons_impl );
        }

        // static auto load(url_view u/* , map_t parameter = map_t() */) -> result<box>;
        static auto open(url_view u) -> result<box>;
    };

    template<typename T>
    struct view_t : buffer::interface_base < T, view_t <T> >
    {
        using base_t = buffer::interface_base< T, view_t >;
        using base_t::view_mapper_t;

        using location_adaptor = location_adaptor_of<T>;

        using interface_t = buffer::interface_type<T>;

        buffer::s_view impl;
        [[no_unique_address]] location_adaptor location;

        view_t(interface_t view);

        view_t(sardine::view_mapper<T> a, buffer::s_view i)
            : base_t(move(a))
            , impl(move(i))
            , location(impl->bytes())
        {}

        auto view() const -> decltype(auto) {
            // impl->bytes() returns the full regions of bytes.
            // location.convert(impl->bytes()) potentially translate the region to a region compatible with T.
            // For instance, if T is emu::cuda::device::span and the region point to host memory, the location will use the coresponding device memory region.
            // this->convert(location.convert(impl->bytes())) will convert the region to a view of type T.
            return this->convert(location.convert(impl->bytes()));
        }

        sardine::url url() const {
            auto url = impl->url();
            this->update_url(url);
            return url;
        }

        template<typename NT>
        auto clone_with_new_view_mapper(sardine::view_mapper<NT> new_accessor) const -> view_t<NT> {
            return view_t<NT>( new_accessor, impl );
        }

    };

    template <typename T, typename Ctx>
    struct producer : buffer::interface_base< T, producer< T, Ctx > >
    {
        using base_t = buffer::interface_base< T, producer >;
        using base_t::view_mapper_t;
        using base_t::view_mapper;

        using location_adaptor = location_adaptor_of<T>;

        using interface_t = buffer::interface_type<T>;

        buffer::s_producer<Ctx> impl;
        [[no_unique_address]] location_adaptor location;

        producer(interface_t view);

        producer(sardine::view_mapper<T> a, buffer::s_producer<Ctx> i)
            : base_t(move(a))
            , impl(move(i))
            , location(impl->bytes())
        {}

        auto view() const -> decltype(auto) {
            // impl->bytes() returns the full regions of bytes.
            // location.convert(impl->bytes()) potentially translate the region to a region compatible with T.
            // For instance, if T is emu::cuda::device::span and the region point to host memory, the location will use the coresponding device memory region.
            // this->convert(location.convert(impl->bytes())) will convert the region to a view of type T.
            return this->convert(location.convert(impl->bytes()));
        }

        void send(Ctx& ctx) { impl->send(ctx); }
        void revert(Ctx& ctx) { impl->revert(ctx); }

        // static auto load(const json::value& jv) -> result<producer>;

        sardine::url url() const {
            auto url = impl->url();
            this->update_url(url);
            return url;
        }

        template<typename NT>
        auto clone_with_new_view_mapper(sardine::view_mapper<NT> new_accessor) const -> producer<NT, Ctx> {
            return producer<NT, Ctx>( new_accessor, impl );
        }

        // sardine::url url() const { return impl->url(); }

        // static auto open(json_t json, map_t parameter = map_t()) -> result<producer>;
        static auto open(url_view u) -> result<producer>;
    };

    template <typename T, typename Ctx>
    struct consumer : buffer::interface_base< T, consumer< T, Ctx > >
    {
        using base_t = buffer::interface_base< T, consumer >;
        using base_t::view_mapper_t;
        using base_t::view_mapper;

        using location_adaptor = location_adaptor_of<T>;

        using interface_t = buffer::interface_type<T>;

        buffer::s_consumer<Ctx> impl;
        [[no_unique_address]] location_adaptor location;

        consumer(interface_t view);

        consumer(sardine::view_mapper<T> a, buffer::s_consumer<Ctx> i)
            : base_t(move(a))
            , impl(move(i))
            , location(impl->bytes())
        {}

        auto view() const -> decltype(auto) {
            // impl->bytes() returns the full regions of bytes.
            // location.convert(impl->bytes()) potentially translate the region to a region compatible with T.
            // For instance, if T is emu::cuda::device::span and the region point to host memory, the location will use the coresponding device memory region.
            // this->convert(location.convert(impl->bytes())) will convert the region to a view of type T.
            return this->convert(location.convert(impl->bytes()));
        }

        void recv(Ctx& ctx) { impl->recv(ctx); }
        void revert(Ctx& ctx) { impl->revert(ctx); }

        static auto load(const json::value& jv) -> result<consumer>;

        sardine::url url() const {
            auto url = impl->url();
            this->update_url(url);
            return url;
        }


        template<typename NT>
        auto clone_with_new_view_mapper(sardine::view_mapper<NT> new_accessor) const -> consumer<NT, Ctx> {
            return consumer<NT, Ctx>( new_accessor, impl );
        }
        // sardine::url url() const { return impl->url(); }

        // static auto open(json_t json, map_t parameter = map_t()) -> result<consumer>;
        static auto open(url_view u) -> result<consumer>;

    };

    template<typename T, typename Ctx>
    struct factory
    {

        buffer::s_factory<Ctx> impl;
        [[no_unique_address]] sardine::view_mapper<T> view_mapper;

        factory(buffer::s_factory<Ctx> impl, sardine::view_mapper<T> view_mapper)
            : impl(move(impl))
            , view_mapper(move(view_mapper))
        {}

        static auto create_impl(url_view u) -> result< buffer::s_factory<Ctx> >;
        static auto create(url_view u) -> result<factory>;

        result< producer<T, Ctx> > create_producer() {
            return impl->create_producer().map([&](buffer::s_producer<Ctx> s_prod) {
                return producer<T, Ctx>{ view_mapper, move(s_prod) };
            });
        }

        result< consumer<T, Ctx> > create_consumer() {
            return impl->create_consumer().map([&](buffer::s_consumer<Ctx> s_cons) {
                return consumer<T, Ctx>{ view_mapper, move(s_cons) };
            });
        }

    };

} // namespace sardine
