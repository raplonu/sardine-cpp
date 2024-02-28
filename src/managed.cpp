#include <sardine/managed.hpp>

#include <sardine/managed/manager.hpp>

#include <boost/lexical_cast.hpp>

#include <string>

namespace sardine
{

    managed::shared_memory& managed_t::shm() const {
        return *shm_;
    }

    managed::segment_manager& managed_t::segment_manager() const {
        return *shm_->get_segment_manager();
    }

    managed::named_range managed_t::named() const {
        return managed::named_range(shm_);
    }

namespace managed
{

    managed_t open(std::string name) {
        return manager::instance().open(name.c_str());
    }

    managed_t create(std::string name, std::size_t file_size) {
        return manager::instance().create(name.c_str(), file_size);
    }

    managed_t open_or_create(std::string name, std::size_t file_size) {
        return manager::instance().open_or_create(name.c_str(), file_size);
    }

    emu::optional<shm_handle> find_handle(const std::byte* ptr) {
        return manager::instance().find_handle(ptr);
    }


namespace detail
{

    emu::optional<url> url_of(span_cb region, std::size_t element_size) {
        return find_handle(region.data()).map([&](auto handle) {

            auto named = handle.shm.named();

            if (auto it = std::ranges::find(named, region.data(), &named_value_t::value); it != named.end())
                return sardine::url(fmt::format("{}://{}/{}/{}/{}", url_scheme, handle.name, it->name(), region.size(), element_size));
            else
                return sardine::url(fmt::format("{}://{}/+{}/{}/{}", url_scheme, handle.name, handle.offset, region.size(), element_size));
        });
    }

    result<managed_area> from_url(url_view url) {
        auto shm = open(url.host());

        auto segments = url.segments();

        if (segments.size() != 3)
            return emu::unexpected(fmt::format("Invalid url {}: path should contains 3 segments", url));

        try {
            auto seg = segments.begin();

            auto position = *seg;

            std::byte* ptr = (position[0] == '+')
                ? &shm.from_offset<std::byte>(boost::lexical_cast<std::size_t>(position)) // we can ignore the first character '+'
                : &shm.open<std::byte>(position.c_str());

            seg++;

            auto size = boost::lexical_cast<std::size_t>(*seg);

            seg++;

            auto element_size = boost::lexical_cast<std::size_t>(*seg);
            if (size % element_size != 0)
                return emu::unexpected(fmt::format("Invalid url {}: size {} is not a multiple of element size {}", url, size, element_size));

            return managed_area(shm, span_b{ptr, size}, element_size);

        } catch (const boost::bad_lexical_cast& e) {
            return emu::unexpected(fmt::format("Invalid url {}: path {} should contains a valid position and offset: {}", url, url.path(), e.what()));
        }
    }

} // namespace detail

    auto view_of(url_view u) -> emu::optional<span_b> {
        if (auto res = detail::from_url(u).map(&managed_area::region); res)
            return *res;
        else
            return emu::nullopt;
    }

} // namespace managed

} // namespace sardine
