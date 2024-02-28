#include <sardine/type.hpp>
#include <sardine/url.hpp>

namespace sardine
{

    auto view_of(url_view u) -> result< span_b > {
        auto scheme = u.scheme();

        // if (scheme == managed::url_scheme) {
        //     if (auto view = managed::view_of(u); view)
        //         return *view;
        //     else
        //         return unexpected(fmt::format("Could not get view from {}", u));
        // }

        if (scheme == region::host::url_scheme) {
            if (auto view = region::host::view_of(u); view)
                return *view;
            else
                return unexpected(fmt::format("Could not get view from {}", u));
        }

        return unexpected(fmt::format("scheme {} not supported", scheme));
    }

    auto url_of(span_cb) -> result< url > {
        return unexpected("Not implemented");
    }

} // namespace sardine
