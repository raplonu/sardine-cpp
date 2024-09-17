#pragma once

#include <sardine/type.hpp>
#include <sardine/view_mapper.hpp>
#include <sardine/error.hpp>

#include <sardine/region/embedded.hpp>

#include <emu/location_policy.hpp>
#include <emu/pointer.hpp>
#include <sardine/memory_converter.hpp>

namespace sardine
{

namespace detail
{

    result<url> url_from_bytes( span_cb bytes, bool allow_local = false );

    /// Returns bytes from url. No type info, no bytes convertion
    result<bytes_and_device> bytes_from_url( const url_view& u );

    inline auto byte_converter_for(emu::dlpack::device_type_t requested_dt) {
        return [requested_dt]( bytes_and_device res ) -> result< span_b > {
            if (requested_dt == res.device.device_type // The device type match
            or requested_dt == emu::dlpack::device_type_t::kDLExtDev) // the requested device type is unspecified
                return res.data;

            return convert_bytes(res, requested_dt);
        };
    }

    /// Returns bytes from url. Type info for special regions and bytes convertion.
    /// Types is needed for some sources such as embedded.
    template<typename T>
    result<span_b> bytes_from_url( const url_view& u ) {
        constexpr auto requested_dt = emu::location_type_of<T>::device_type;

        //here handle cases where opening url need to also know the type
        // but the result is still bytes.
        auto scheme = u.scheme();

        result<bytes_and_device> bytes_and_device;

        if ( scheme == region::embedded::url_scheme )
            bytes_and_device = region::embedded::bytes_from_url<T>( u, requested_dt );
        else
            bytes_and_device = detail::bytes_from_url(u );

        // Once we have the bytes, convert then if necessary.
        return bytes_and_device.and_then(byte_converter_for(requested_dt));
    }

} // namespace detail

    template<typename T>
    auto from_url( const url_view& u ) {
        if constexpr (std::same_as<T, url>)
            // Special case when explicitly asks for a url
            // we return what we have regardless of if there is a url or not.
            //Note: maybe we could open the url as a string_view ?
            return result<url>{ url{u} };
        else {
            using return_type = result< typename view_mapper<T>::convert_type >;
            // Using 'if constexpr', we have to manage different return type. using lambda here to specify
            // it just here ─┐
            //               ▼
            return [&] () -> return_type {

                auto view = EMU_UNWRAP( detail::bytes_from_url<T>( u ) );

                return make_view_mapper< T >(u.params())
                    .map([&view](auto as) -> decltype(auto) {
                        return wrap_ref(as.convert(view));
                    });
            }(); // immediately call.
        }
    }

    template<typename T>
    result<url> url_of(const T& value, bool allow_local = false) {
        if constexpr ( cpts::url_aware<T> )
            return value.url();
        else {
            auto view = as_span_of_bytes(value);

            if ( auto url = detail::url_from_bytes( view, allow_local ); url ) {
                sardine::update_url( *url, value);
                return *url;
            }
        }

        return make_unexpected( error::url_resource_not_registered );
    }

} // namespace sardine
