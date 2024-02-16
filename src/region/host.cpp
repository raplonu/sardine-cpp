#include <sardine/region/host.hpp>
#include <sardine/region/host/manager.hpp>

#include <boost/lexical_cast.hpp>

namespace sardine::region::host
{

    view_b open(std::string name) {
        return manager::instance().open(name);
    }

    view_b create(std::string name, std::size_t file_size) {
        return manager::instance().create(name, file_size);
    }

    view_b open_or_create(std::string name, std::size_t file_size) {
        return manager::instance().open_or_create(name, file_size);
    }

    emu::optional<shm_handle> find_handle(const std::byte* ptr) {
        return manager::instance().find_handle(ptr);
    }

namespace detail
{

    emu::optional<url> url_of(emu::span<const std::byte> hv) {
        return find_handle(hv.data()).map([&](shm_handle handle) {

            return sardine::url(fmt::format("{}://{}/{}/{}", url_scheme, handle.name, handle.offset, hv.size()));
        });
    }

    result<view_b> from_url(url_view url) {
        auto data = open(url.host());

        auto path = url.path();

        // get the path and ignore the first '/'
        auto path_v = std::string_view(path).substr(1);

        if (path_v.size() <= 1)
            emu::unexpected(fmt::format("Invalid url {}: path {} is invalid", url, path_v));

        auto slash_count = std::ranges::count(path_v, '/');
        if (slash_count != 1)
            emu::unexpected(fmt::format("Invalid url {}: path {} should only contains 2 elements in path", url, path_v));

        auto slash_pos = path_v.find('/');
        if (slash_pos == std::string::npos)
            emu::unexpected(fmt::format("Invalid url {}: path {} should only contains 2 elements in path", url, path_v));

        auto offset = boost::lexical_cast<std::size_t>(path_v.substr(0, slash_pos));
        if (offset > data.size())
            emu::unexpected(fmt::format("Invalid url {}: offset {} is out of range, limit is {}", url, offset, data.size()));

        auto size = boost::lexical_cast<std::size_t>(path_v.substr(slash_pos + 1));
        if (offset + size > data.size())
            emu::unexpected(fmt::format("Invalid url {}: size {} is out of range, limit is {}", url, size, data.size() - offset));

        return data.subspan(offset, size);
    }

} // namespace detail

    auto view_of(url_view u) -> emu::optional<span_b> {
        if (auto res = detail::from_url(u); res)
            return *res;
        else
            return emu::nullopt;

    }

} // namespace sardine::region::host
