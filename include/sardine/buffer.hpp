#pragma once

#include "buffer/impl.hpp"
#include <sardine/buffer/base.hpp>
#include <sardine/buffer/impl.hpp>
#include <sardine/buffer/ring.hpp>

namespace sardine
{

    template<typename Ctx, typename T>
    producer<std::decay_t<T>, Ctx> make_producer(T&& value) {
        return producer<std::decay_t<T>, Ctx>(EMU_FWD(value));
    }

    template<typename Ctx, typename T>
    consumer<std::decay_t<T>, Ctx> make_consumer(T&& value) {
        return consumer<std::decay_t<T>, Ctx>(EMU_FWD(value));
    }

    template <typename T, typename Ctx>
    box<T, Ctx>::box(interface_t view)
        : base_t(view_mapper_from_view(view))
        , prod_impl(buffer::make_s_producer<Ctx>(buffer::native::producer<host_context>{as_span_of_bytes(view)}))
        , cons_impl(buffer::make_s_consumer<Ctx>(buffer::native::consumer<host_context>{as_span_of_bytes(view)}))
        , storage(cons_impl->bytes())
        , value(storage.init(view_mapper().convert(cons_impl->bytes())))
    {}

    template <typename T>
    view_t<T>::view_t(interface_t view)
        : base_t(view_mapper_from_view(view))
        , impl(buffer::make_s_view(buffer::native::view_t{as_span_of_bytes(view)}))
        , location(impl->bytes())
    {}

    template <typename T, typename Ctx>
    producer<T, Ctx>::producer(interface_t view)
        : base_t(view_mapper_from_view(view))
        , impl(buffer::make_s_producer<Ctx>(buffer::native::producer<Ctx>{as_span_of_bytes(view)}))
        , location(impl->bytes())
    {}

    template <typename T, typename Ctx>
    consumer<T, Ctx>::consumer(interface_t view)
        : base_t(view_mapper_from_view(view))
        , impl(buffer::make_s_consumer<Ctx>(buffer::native::consumer<Ctx>{as_span_of_bytes(view)}))
        , location(impl->bytes())
    {}

    template<typename T, typename Ctx>
    auto factory<T, Ctx>::create_impl(url_view u) -> result<buffer::s_factory<Ctx>> {
        auto scheme = u.scheme();

        constexpr static auto requested_device_type = emu::location_type_of<T>::device_type;

        // using proxy_t = buffer::proxy_type<T>;

        if (scheme == ring::url_scheme)
            return ring::factory<Ctx>::create(u, requested_device_type);
        // if (scheme == json::url_scheme)
        //     return json::factory<proxy_t, Ctx>::create(u);
        // else if (scheme == region::host::url_scheme)
        //     return region::host::factory<Ctx>::create(u, requested_device_type);
        // else if (scheme == region::cuda::device::url_scheme)
        //     return region::cuda::device::factory<Ctx>::create(u, requested_device_type);
        // else if (scheme == managed::url_scheme)
        //     return managed::factory<Ctx>::create(u);
        else
            return buffer::default_factory<Ctx>::create(u, requested_device_type);
    }

    template<typename T, typename Ctx>
    auto factory<T, Ctx>::create(url_view u) -> result<factory> {
        auto scheme = u.scheme();

        result<buffer::s_factory<Ctx>> res = create_impl(u);
        EMU_TRUE_OR_RETURN_ERROR( res );

        return sardine::view_mapper<T>::create(*res.value())
            .map([&](auto view_mapper) {
                return factory{res.value(), view_mapper};
            });
    }

    template<typename T, typename Ctx>
    auto box<T, Ctx>::open(url_view u) -> result<box> {
        return factory<T, Ctx>::create(u)
            .and_then([](auto f) -> result<box> {
                auto prod = f.impl->create_producer();
                EMU_TRUE_OR_RETURN_ERROR( prod );
                auto cons = f.impl->create_consumer();
                EMU_TRUE_OR_RETURN_ERROR( cons );
                return box<T, Ctx>(f.view_mapper, *prod, *cons);
            }
        );
    }

    template<typename T, typename Ctx>
    auto producer<T, Ctx>::open(url_view u) -> result<producer> {
        return factory<T, Ctx>::create(u)
            .and_then([](auto f) {
                return f.create_producer();
            }
        );
    }

    template<typename T, typename Ctx>
    auto consumer<T, Ctx>::open(url_view u) -> result<consumer> {
        return factory<T, Ctx>::create(u)
            .and_then([](auto f) {
                return f.create_consumer();
            }
        );
    }

    // template<typename T, typename Ctx>
    // auto factory<T, Ctx>::create(const json::value& jv) -> result<factory> {
    //     return json::factory<T, Ctx>::create(jv)
    //         .and_then([](auto&& p_impl) {
    //             return sardine::accessor<T>::create(*p_impl).map([&](auto accessor) {
    //                 return factory{p_impl, accessor};
    //             });
    //         });
    // }

    // // template<typename T>
    // // auto box<T>::load(const json::value& jv) -> result<box> {
    // //     return factory<T, host_context>::create(jv)
    // //         .and_then([](auto f) {
    // //             return f.create_box();
    // //         }
    // //     );
    // // }

    // template<typename T, typename Ctx>
    // auto consumer<T, Ctx>::load(const json::value& jv) -> result<consumer> {
    //     return factory<T, Ctx>::create(u)
    //         .and_then([](auto&& f) {
    //             return f.create_consumer();
    //         }
    //     );
    // }

    // template<typename T, typename Ctx>
    // auto producer<T, Ctx>::load(const json::value& jv) -> result<producer> {
    //     return factory<T, Ctx>::create(u)
    //         .and_then([](auto&& f) {
    //             return f.create_producer();
    //         }
    //     );
    // }

} // namespace sardine

template<typename T, typename Ctx, typename CharT>
struct fmt::formatter<sardine::box<T, Ctx>, CharT> {

    constexpr auto parse(format_parse_context& ctx) {
        return ctx.begin();
    }

    template<typename FormatContext>
    auto format(const sardine::box<T, Ctx>& box, FormatContext& ctx) {
        return fmt::format_to(ctx.out(), "value({})", box.value);
    }
};

template<typename T, typename Ctx, typename CharT>
struct fmt::formatter<sardine::producer<T, Ctx>, CharT> {

    constexpr auto parse(format_parse_context& ctx) {
        return ctx.begin();
    }

    template<typename FormatContext>
    auto format(const sardine::producer<T, Ctx>& value, FormatContext& ctx) {
        return fmt::format_to(ctx.out(), "producer({})", value.view());
    }
};

template<typename T, typename Ctx, typename CharT>
struct fmt::formatter<sardine::consumer<T, Ctx>, CharT> {

    constexpr auto parse(format_parse_context& ctx) {
        return ctx.begin();
    }

    template<typename FormatContext>
    auto format(const sardine::consumer<T, Ctx>& value, FormatContext& ctx) {
        return fmt::format_to(ctx.out(), "consumer({})", value.view());
    }
};
