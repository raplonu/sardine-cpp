#pragma once

#include <sardine/type.hpp>
#include <sardine/type/url.hpp>
#include <sardine/region/host/utility.hpp>

namespace sardine::region::host
{

    span_b open(string name);

    span_b create(string name, size_t size);

    span_b open_or_create(string name, size_t size);

    template<typename T>
    span<T> open(string name) {
        return emu::as_t<T>(open(name));
    }

    template<typename T>
    span<T> create(string name, size_t size) {
        return emu::as_t<T>(create(name, size * sizeof(T)));
    }

    template<typename T>
    span<T> open_or_create(string name, size_t size) {
        return emu::as_t<T>(open_or_create(name, size * sizeof(T)));
    }

    optional<shm_handle> find_handle(const byte* ptr);

    template<typename T>
    concept can_handle_type = std::is_trivial_v<T>;

    constexpr auto url_scheme = "host";

    optional<url> url_from_bytes(span_cb data);

    result<bytes_and_device> bytes_from_url(url_view u);

} // namespace sardine::region::host
