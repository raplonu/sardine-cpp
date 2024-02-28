#include <sardine/region/host.hpp>
#include <sardine/region/host/manager.hpp>

#include <boost/lexical_cast.hpp>

namespace sardine::region::host
{

    span_b open(std::string name) {
        return manager::instance().open(name);
    }

    span_b create(std::string name, std::size_t file_size) {
        return manager::instance().create(name, file_size);
    }

    span_b open_or_create(std::string name, std::size_t file_size) {
        return manager::instance().open_or_create(name, file_size);
    }

    emu::optional<memory_handle> find_handle(const std::byte* ptr) {
        return manager::instance().find_handle(ptr);
    }

namespace detail
{

    emu::optional<url> url_of(span_cb data) {
        return find_handle(data.data()).map([&](memory_handle handle) {

            return sardine::url(fmt::format("{}://{}/{}/{}", url_scheme, handle.name, handle.offset, data.size()));
        });
    }

} // namespace detail

    result<span_b> view_of(url_view url) {
        auto data = open(url.host());

        auto segments = url.segments();

        if (segments.size() != 2)
            return emu::unexpected(fmt::format("Invalid url {}: path should contains 2 elements in path", url));

        auto seg = segments.begin();

        auto offset = boost::lexical_cast<std::size_t>(*seg);
        if (offset > data.size())
            return emu::unexpected(fmt::format("Invalid url {}: offset {} is out of range, limit is {}", url, offset, data.size()));

        seg++;

        auto size = boost::lexical_cast<std::size_t>(*seg);
        if (offset + size > data.size())
            return emu::unexpected(fmt::format("Invalid url {}: size {} is out of range, limit is {}", url, size, data.size() - offset));

        // seg++;

        // auto element_size = boost::lexical_cast<std::size_t>(*seg);
        // if (size % element_size != 0)
        //     return emu::unexpected(fmt::format("Invalid url {}: size {} is not a multiple of element size {}", url, size, element_size));

        return data.subspan(offset, size);
    }

} // namespace sardine::region::host
