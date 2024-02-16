#pragma once

#include <sardine/type.hpp>
#include <sardine/json.hpp>
#include <sardine/managed.hpp>
#include <sardine/region/host.hpp>


#include <emu/concepts.hpp>

namespace sardine
{

    auto view_of(url_view u) -> result< span_b >;

    template<typename T, typename Result = std::conditional_t<std::is_reference_v<T>, std::reference_wrapper<std::remove_reference_t<T>>, T>>
    auto from_url(url_view u) -> result<Result> {
        auto scheme = u.scheme();

        if (scheme == json::url_scheme) {
            if constexpr ( json::can_handle_type<T> )
                return json::from_url<T>(u);
            else
                return emu::unexpected(fmt::format("Type {} not supported by json", emu::type_name<T>));
        }
        if (scheme == managed::url_scheme) {
            if constexpr (managed::can_handle_type<T>)
                return managed::from_url<T>(u);
            else
                return emu::unexpected(fmt::format("Type {} not supported by managed", emu::type_name<T>));
        }
        if (scheme == region::host::url_scheme) {
            if constexpr ( region::host::can_handle_type<T> )
                return region::host::from_url<T>(u);
            else
                return emu::unexpected(fmt::format("Type {} not supported by host", emu::type_name<T>));
        }
        //TODO: enable accessing from view_of
        // if (auto span = view_of(u); span) {
        //     return as_view<T>(*span, u);
        // }
        //TODO: enable accessing from cuda
        // if (scheme == region::cuda::url_scheme) {
        //     if constexpr ( emu::cpts::device_span<T> )
        //         return region::cuda::from_url<T>(u);
        //     else
        //         return emu::unexpected(fmt::format("Type {} not supported by cuda device", emu::type_name<T>));
        // }
        return emu::unexpected(fmt::format("scheme {} not supported", scheme));
    }

    template<typename T>
    auto url_of(const T& value) -> result<url> {

        if constexpr ( cpts::json<T> )
            if (auto res = json::url_of(value); res)
                return *res;

        if constexpr ( emu::cpts::view<T> )
            if (auto res = region::host::url_of(value); res)
                return *res;

        // if constexpr ( emu::cpts::device_span<T> )
        //     if (auto res = region::cuda::url_of(value); res)
        //         return *res;

        if (auto res = managed::url_of(value); res)
            return *res;

        return emu::unexpected(fmt::format("Type {} not found", emu::type_name<T>));
    }

} // namespace sardine