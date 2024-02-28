#pragma once

#include <sardine/buffer/base.hpp>
#include <sardine/accessor.hpp>
#include <sardine/buffer/region/host.hpp>
#include <sardine/buffer/json.hpp>
#include <sardine/buffer/managed.hpp>

namespace sardine
{

    template <typename T>
    box<T>::box(span_b view, sardine::accessor<T> accessor)
        : value(std::move(view))
        , accessor(std::move(accessor))
    {}

    template <typename T>
    box::box(interface_t view)
        : box(make_s_producer(native::producer<host_ctx>{view})
            , make_s_consumer(native::consumer<host_ctx>{view})
            , accessor(view)
        )
    {}

    template <typename T, typename Ctx>
    producer::producer(interface_t view)
        : impl(make_s_producer(native::producer<Ctx>{view}))
        , accessor(view)
    {}

    template <typename T, typename Ctx>
    consumer::consumer(interface_t view)
        : impl(make_s_consumer(native::consumer<Ctx>{view}))
        , accessor(view)
    {}

    template<typename T, typename Ctx>
    auto factory<T, Ctx>::create_impl(url_view u, map_t parameter) -> result<s_factory<Ctx>> {
        auto scheme = u.scheme();

        // copy url params into parameter
        // unless parameter already contains the field.
        try {
            json::update_from_url_param(parameter, u.params());
        } catch (const jsoncons::ser_error& e) {
            return emu::unexpected(fmt::format("invalid url: {}", e.what()));
        }

        using proxy_t = buffer::proxy_type<T>;

        if (scheme == ring::url_scheme)
            return ring::factory<proxy_t, Ctx>::create(u, parameter);
        if (scheme == json::url_scheme)
            return json::factory<proxy_t, Ctx>::create(u, parameter);
        else if (scheme == region::host::url_scheme)
            return region::host::factory<Ctx>::create(u, parameter);
        else if (scheme == managed::url_scheme)
            return managed::factory<Ctx>::create(u, parameter);
        else
            return emu::unexpected(fmt::format("scheme {} not supported", scheme));

    }

    template<typename T, typename Ctx>
    auto factory<T, Ctx>::create(url_view u, map_t parameter) -> result<factory> {
        auto scheme = u.scheme();

        // copy url params into parameter
        // unless parameter already contains the field.
        try {
            json::update_from_url_param(parameter, u.params());
        } catch (const jsoncons::ser_error& e) {
            return emu::unexpected(fmt::format("invalid url: {}", e.what()));
        }

        result<s_factory<Ctx>> res = create_impl(u, parameter);

        return res
            .and_then([](auto ptr) { return sardine::accessor<T>::create(*ptr); })
            .map([&](auto accessor) {
                return factory{res.value(), accessor};
            });


        // return res.and_then([](auto p_impl) {
        //     return sardine::accessor<T>::create(*p_impl).map([&](auto accessor) {
        //         return factory{p_impl, accessor};
        //     });
        // });
    }

    template<typename T, typename Ctx>
    auto factory<T, Ctx>::create(json_t json, map_t parameter) -> result<factory> {
        return json::factory<T, Ctx>::create(json, parameter)
            .and_then([](auto&& p_impl) {
                return sardine::accessor<T>::create(*p_impl).map([&](auto accessor) {
                    return factory{p_impl, accessor};
                });
            });
    }

    template<typename T>
    auto box<T>::open(url_view u, map_t parameter) -> result<box> {
        return factory<T, host_ctx>::create(u, parameter)
            .and_then([](auto f) {
                return f.create_box();
            }
        );
    }

    template<typename T>
    auto box<T>::open(json_t json, map_t parameter) -> result<box> {
        return factory<T, host_ctx>::create(json, parameter)
            .and_then([](auto&& f) {
                return f.create_box();
            }
        );
    }

    template<typename T, typename Ctx>
    auto consumer<T, Ctx>::open(url_view u, map_t parameter) -> result<consumer> {
        return factory<T, Ctx>::create(u, parameter)
            .and_then([](auto&& f) {
                return f.create_consumer();
            }
        );
    }

    template<typename T, typename Ctx>
    auto consumer<T, Ctx>::open(json_t json, map_t parameter) -> result<consumer> {
        return factory<T, Ctx>::create(json, parameter)
            .and_then([](auto&& f) {
                return f.create_consumer();
            }
        );
    }

    template<typename T, typename Ctx>
    auto producer<T, Ctx>::open(url_view u, map_t parameter) -> result<producer> {
        return factory<T, Ctx>::create(u, parameter)
            .and_then([](auto&& f) {
                return f.create_producer();
            }
        );
    }

    template<typename T, typename Ctx>
    auto producer<T, Ctx>::open(json_t json, map_t parameter) -> result<producer> {
        return factory<T, Ctx>::create(json, parameter)
            .and_then([](auto&& f) {
                return f.create_producer();
            }
        );
    }

} // namespace sardine

template<typename T, typename CharT>
struct fmt::formatter<sardine::box<T>, CharT> {

    constexpr auto parse(format_parse_context& ctx) {
        return ctx.begin();
    }

    template<typename FormatContext>
    auto format(const sardine::box<T>& box, FormatContext& ctx) {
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
