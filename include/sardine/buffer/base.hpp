#pragma once

#include <sardine/type.hpp>
#include <sardine/url.hpp>
#include <sardine/json.hpp>
#include <sardine/context.hpp>
#include <sardine/accessor.hpp>

#include <emu/concepts.hpp>

#include <vector>
#include <memory>
#include <cstddef>

namespace sardine
{

    /**
     * @brief Additional parameter besides the url.
     *
     * It's based on sardine::json_t
     *
     */
    using map_t = json_t;

namespace buffer
{

namespace detail
{

    template <typename T>
    struct adaptor_type {
        using value_type = T;
        using proxy_type = T;
        using interface_type = T&;
    };

    template <cpts::view V>
    struct adaptor_type< V > {
        using value_type = typename V::value_type;
        using proxy_type = std::span<value_type>;
        using interface_type = V;
    };

} // namespace detail

    /// The underlying type
    template<typename T>
    using value_type = typename detail::adaptor_type<T>::value_type;

    /// internal representation type for typed implementation.
    template<typename T>
    using proxy_type = typename detail::adaptor_type<T>::proxy_type;

    /// Type returned by producer and consumer.
    template<typename T>
    using interface_type = typename detail::adaptor_type<T>::interface_type;

namespace interface
{

    struct buffer
    {
        virtual ~buffer() = default;

        virtual span_b view() = 0;
        virtual sardine::url url() = 0;
    };

    template <typename Ctx>
    struct producer
    {
        virtual ~producer() = default;

        virtual span_b view() = 0;
        virtual void   send(Ctx&) = 0;
        virtual void   revert() = 0;

        virtual sardine::url url() = 0;
    };

    template <typename Ctx>
    struct consumer
    {
        virtual ~consumer() = default;

        virtual span_b view() = 0;
        virtual void   recv(Ctx&) = 0;
        virtual void   revert() = 0;

        virtual sardine::url url() = 0;
    };

} // namespace interface

} // namespace buffer

    template<typename Ctx>
    using s_producer = std::shared_ptr< buffer::interface::producer<Ctx> >;

    template<typename Ctx>
    using s_consumer = std::shared_ptr< buffer::interface::consumer<Ctx> >;

namespace buffer::interface
{

    template<typename Ctx>
    struct factory : sardine::interface::md_descriptor
    {
        virtual ~factory() = default;

        //Note: factory cannot guarantee that the producer and consumer are always available.
        // Some factories may be read-only, some may be write-only (unlikely).

        virtual result< s_producer<Ctx> > create_producer() = 0;
        virtual result< s_consumer<Ctx> > create_consumer() = 0;
    };

} // namespace buffer::interface

    template<typename Ctx>
    using s_factory = std::shared_ptr< buffer::interface::factory<Ctx> >;

    template<typename T>
    struct storage
    {
        // Note: empty storage since T is not a view.
        storage(span_b shm_data) {}

        // span_b data() {
        //     return std::as_writable_bytes(std::span{&value, 1});
        // }

        T init(T& shm_data) {
            return shm_data;
        }
    };

    template<cpts::view V>
    struct storage< V >
    {
        //TODO: use unique_ptr instead of vector.
        std::vector< std::byte > local_data;

        storage(span_b shm_data):
            local_data(shm_data.begin(), shm_data.end())
        {}

        // span_b data() {
        //     return local_data;
        // }

        V init(V shm_data) {
            using element_type = typename V::element_type;

            auto ptr = reinterpret_cast<element_type*>(local_data.data());

            if constexpr (cpts::mdview<V>)
                return V(ptr, shm_data.mapping);
            else
                return V(ptr, shm_data.size());
        }
    };

    template<typename T>
    struct box
    {
        using interface_t = buffer::interface_type<T>;

        s_producer<host_ctx> prod_impl;
        s_consumer<host_ctx> cons_impl;

        // accessor may be empty if the T is not a mdspan.
        [[no_unique_address]] sardine::accessor<T> accessor;
        // storage may be empty if the T is not a view.
        [[no_unique_address]] sardine::storage<T> storage;
        T value;

        box(interface_t view);

        box(
            s_producer<host_ctx> p_impl,
            s_consumer<host_ctx> c_impl,
            sardine::accessor<T> a
        )
            : prod_impl(std::move(p_impl))
            , cons_impl(std::move(c_impl))
            , accessor(std::move(a))
            , storage(cons_impl->view())
            , value(storage.init(accessor.convert(cons_impl->view())))
        {}


        void send() {
            accessor.copy(value, accessor.convert(prod_impl->view()));
            prod_impl->send(default_ctx());
        }
        void recv() {
            cons_impl->recv(default_ctx());
            accessor.copy(accessor.convert(cons_impl->view()), value);
        }

        void revert() {
            prod_impl->revert();
            cons_impl->revert();
        }

        sardine::url url() const { return cons_impl->url(); }

        static auto open(url_view u, map_t parameter = map_t()) -> result<box>;
        // static auto open(json_t json, map_t parameter = map_t()) -> result<box>;
    };

    template <typename T, typename Ctx>
    struct producer
    {
        using interface_t = buffer::interface_type<T>;

        s_producer<Ctx> impl;
        [[no_unique_address]] sardine::accessor<T> accessor;

        producer(interface_t view);

        interface_t view() const {
            return accessor.convert(impl->view());
        }

        void send(Ctx& ctx) { impl->send(ctx); }
        void revert() { impl->revert(); }
        sardine::url url() const { return impl->url(); }

        static auto open(url_view u, map_t parameter = map_t()) -> result<producer>;
        // static auto open(json_t json, map_t parameter = map_t()) -> result<producer>;

    };

    template <typename T, typename Ctx>
    struct consumer
    {
        using interface_t = buffer::interface_type<T>;

        s_consumer<Ctx> impl;
        [[no_unique_address]] sardine::accessor<T> accessor;

        consumer(interface_t view);

        interface_t view() const {
            return accessor.convert(impl->view());
        }

        void recv(Ctx& ctx) { impl->recv(ctx); }
        void revert() { impl->revert(); }
        sardine::url url() const { return impl->url(); }

        static auto open(url_view u, map_t parameter = map_t()) -> result<consumer>;
        // static auto open(json_t json, map_t parameter = map_t()) -> result<consumer>;

    };

    template<typename T, typename Ctx>
    struct factory
    {

        s_factory<Ctx> impl;
        [[no_unique_address]] sardine::accessor<T> accessor;

        factory(s_factory<Ctx> impl, sardine::accessor<T> accessor)
            : impl(std::move(impl))
            , accessor(accessor)
        {}

        static auto create_impl(url_view u, map_t parameter = map_t()) -> result< s_factory<Ctx> >;
        static auto create(url_view u, map_t parameter = map_t()) -> result<factory>;
        static auto create(json_t j, map_t parameter = map_t()) -> result<factory>;

        result< box<T> > create_box() {
            auto prod = impl->create_producer();
            if (!prod) return unexpected(prod.error());

            auto cons = impl->create_consumer();
            if (!cons) return unexpected(cons.error());

            return box<T>{
                *std::move(prod),
                *std::move(cons),
                accessor
            };
        }

        result< producer<T, Ctx> > create_producer() {
            return impl->create_producer().map([&](s_producer<Ctx> s_prod) {
                return producer<T, Ctx>{ std::move(s_prod), accessor };
            });
        }

        result< consumer<T, Ctx> > create_consumer() {
            return impl->create_consumer().map([&](s_consumer<Ctx> s_cons) {
                return consumer<T, Ctx>{ std::move(s_cons), accessor };
            });
        }

    };

} // namespace sardine
