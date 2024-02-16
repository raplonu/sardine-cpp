#pragma once

#include <sardine/type.hpp>
#include <sardine/accessor.hpp>
#include <sardine/json/utility.hpp>
#include <sardine/type/url.hpp>
#include <sardine/region/host/utility.hpp>

#include <emu/optional.hpp>

namespace sardine::region::host
{

    view_b open(std::string name);

    view_b create(std::string name, std::size_t size);

    view_b open_or_create(std::string name, std::size_t size);

    emu::optional<shm_handle> find_handle(const std::byte* ptr);

namespace detail
{

    emu::optional<url> url_of(emu::span<const std::byte> data);

    result<view_b> from_url(url_view url);

} // namespace detail

    template<typename T>
    concept can_handle_type = std::is_trivial_v<T> or emu::cpts::view<T>;

    template<typename T>
    emu::optional<url> url_of(const T& data) {
        return detail::url_of(emu::as_bytes(std::span{&data, 1})).map([&](auto url) {
            sardine::update_url(url, data);
            return url;
        });
    }

    template<typename T>
    emu::optional<url> url_of(emu::span<T> data) {
        return detail::url_of(emu::as_bytes(data)).map([&](auto url) {
            sardine::update_url(url, data);
            return url;
        });
    }


    template<emu::cpts::mdspan MdSpan>
    emu::optional<url> url_of(const MdSpan& mdspan) {
        emu::span span{mdspan.data_handle(), mdspan.mapping().required_span_size()};

        return detail::url_of(emu::as_bytes(span)).map([&](auto url) {
            // update the url with the mdspan shape and strides.
            sardine::update_url(url, mdspan);

            return url;
        });
    }

    auto view_of(url_view u) -> emu::optional<span_b>;

    template<typename T>
    auto from_url(url_view url) -> result<T> {
        return detail::from_url(url)
            .and_then([&](auto span) {
                auto j = json::from_url_param(url.params());

                return make_accessor<T>(j).map([&](auto as) { return as.convert(span); });
            }
        );
    }

    constexpr auto url_scheme = "host";

} // namespace sardine::region::host
