#pragma once

#include <sardine/type.hpp>
#include <sardine/accessor.hpp>
#include <sardine/json/utility.hpp>
#include <sardine/type/url.hpp>
#include <sardine/region/host/utility.hpp>

#include <emu/optional.hpp>

namespace sardine::region::host
{

    span_b open(std::string name);

    span_b create(std::string name, std::size_t size);

    span_b open_or_create(std::string name, std::size_t size);

    optional<memory_handle> find_handle(const std::byte* ptr);

namespace detail
{

    optional<url> url_of(span_cb data);

    // result<span_b> from_url(url_view url);

} // namespace detail

    template<typename T>
    concept can_handle_type = std::is_trivial_v<T>;

    constexpr auto url_scheme = "host";

    result<span_b> view_of(url_view u);

    template<typename T>
    optional<url> url_of(const T& value) {
        return detail::url_of(as_span(value)).map([&](auto url) {
            sardine::update_url(url, value);
            return url;
        });
    }


    template<typename T>
    auto from_url(url_view url) -> result<return_type<T>> {
        auto view = view_of(url);
        if (not view) return unexpected(view.error());

        return make_accessor<T>(url.params())
            .map([&](auto as) { return as.convert(*view); });
    }

} // namespace sardine::region::host
