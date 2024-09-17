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

    template<typename T>
    auto from_json( const json::value& json ) {
        if constexpr (std::same_as<T, json::value>)
            // Special case when explicitly asks for a url
            // we return what we have regardless of if there is a url or not.
            //Note: maybe we could open the url as a string_view ?
            return result<json::value>{ json };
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

} // namespace sardine
