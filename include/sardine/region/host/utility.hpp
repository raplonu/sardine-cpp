#pragma once

#include <emu/span.hpp>
#include <emu/cstring_view.hpp>

#include <boost/interprocess/shared_memory_object.hpp>
#include <boost/interprocess/mapped_region.hpp>


namespace sardine::region::host
{
    using view_b = emu::span<std::byte>;

    using handle = boost::interprocess::mapped_region;

    struct shm_handle {
        emu::cstring_view name;
        std::size_t offset;
    };

    inline auto map(const handle &r) -> view_b {
        return {static_cast<std::byte*>(r.get_address()), r.get_size()};
    }

} // namespace sardine::region::host
