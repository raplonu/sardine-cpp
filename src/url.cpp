#include <boost/url/src.hpp>

#include <sardine/url.hpp>

namespace sardine
{

    auto view_of(url_view u) -> result<std::span<std::byte> > {
        auto scheme = u.scheme();

        if (scheme == managed::url_scheme) {
            if (auto view = managed::view_of(u); view)
                return *view;
            else
                return emu::unexpected(fmt::format("Could not get view from {}", u));
        }

        if (scheme == region::host::url_scheme) {
            if (auto view = region::host::view_of(u); view)
                return *view;
            else
                return emu::unexpected(fmt::format("Could not get view from {}", u));
        }

        return emu::unexpected(fmt::format("scheme {} not supported", scheme));
    }

} // namespace sardine