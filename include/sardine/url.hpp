#pragma once

#include "view_mapper.hpp"
#include <sardine/type.hpp>
#include <sardine/view_mapper.hpp>
#include <sardine/error.hpp>

#include <emu/location_policy.hpp>
#include <emu/pointer.hpp>

namespace sardine
{

namespace detail
{

    result<span_b> bytes_from_url( url_view u, emu::dlpack::device_type_t requested_device_type );

    result<url> url_from_bytes( span_cb bytes, bool allow_local = false );

} // namespace detail

    // result<span_b> bytes_from_url( url_view u, emu::dlpack::device_type_t requested_device_type );

    template<typename T>
    auto from_url( url_view u ) {
        if constexpr (std::same_as<T, url>)
            // Special case when explicitly asks for a url
            // we return what we have regardless of if there is a url or not.
            return url{u};
        else {
            using return_type = result< typename view_mapper<T>::convert_type >;
            using location_policy = emu::location_type_of<T>;
            if (auto view = detail::bytes_from_url(u, location_policy::device_type); view)
                return make_view_mapper< T >(u.params())
                    .map([&](auto as) {
                        return wrap_ref(as.convert(*view));
                    });

            return return_type(make_unexpected( error::url_unknown_scheme ));
        }
    }

    // result<url> url_from_bytes( span_cb bytes, emu::dlpack::device_t device, bool allow_local = false );

    template<typename T>
    result<url> url_of(const T& value, bool allow_local = false) {
        if constexpr ( cpts::url_aware<T> )
            return value.url();
        else {
            auto view = as_span_of_bytes(value);
            // auto device = emu::get_device_of_pointer(view.data());

            // EMU_TRUE_OR_RETURN_ERROR(device);

            if ( auto url = detail::url_from_bytes( view, allow_local ); url ) {
                sardine::update_url( *url, value);
                return *url;
            }
        }

        return make_unexpected( error::url_resource_not_registered );
    }

} // namespace sardine
