#pragma once

#include "view_mapper.hpp"
#include <sardine/type.hpp>
#include <sardine/view_mapper.hpp>
#include <sardine/error.hpp>

namespace sardine
{

namespace detail
{

    optional< result<span_b> > bytes_from_url( url_view u );

    optional<url> url_from_bytes( span_cb bytes, bool allow_local = false );

} // namespace detail

    result<span_b> bytes_from_url( url_view u );

    template<typename T>
    result<T> from_url( url_view u ) {
        if (auto view = bytes_from_url(u); view)
            return make_view_mapper< emu::rm_ref< T > >(u.params())
                .map([&](auto as) {
                    return wrap_ref<T>(as.convert(*view));
                });

        return make_unexpected( error::url_unknown_scheme );
    }

    // Special case when explicitly asks for a url
    // we return what we have regardless of if there is a url or not.
    template<>
    inline result<url> from_url<url>( url_view u ) {
        return url{u};
    }

    result<url> url_from_bytes( span_cb bytes, bool allow_local = false );

    template<typename T>
    result<url> url_of(const T& value, bool allow_local = false) {
        if constexpr ( cpts::url_aware<T> )
            return value.url();
        else {
            auto view = as_span_of_bytes(value);

            if ( auto url = url_from_bytes( view, allow_local ); url ) {
                sardine::update_url( *url, value);
                return *url;
            }
        }

        return make_unexpected( error::url_resource_not_registered );
    }

} // namespace sardine
