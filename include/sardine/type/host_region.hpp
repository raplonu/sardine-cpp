#pragma once

#include <sardine/detail/region.hpp>

#include <emu/misc/location.h>

#include <boost/interprocess/mapped_region.hpp>

#include <span>
#include <memory>

namespace sardine
{
    using host_mapped_region = boost::interprocess::mapped_region;

    inline emu::location::host_t location(const host_mapped_region &) {
        return {};
    }

    using host_region = region<emu::location::host_t>;

    inline auto map(const host_mapped_region &r) {
        return region<emu::location::host_t>{static_cast<std::byte*>(r.get_address()), r.get_size(), location(r)};
    }

    template<typename T>
    auto as_span(const host_region &region, params_ref params) {
        // copy ptr and size to prevent modifying the region.
        auto* ptr = reinterpret_cast<void*>(region.ptr);
        auto size = region.size;

        // Align the pointer and size to the alignment of T.
        std::align(alignof(T), sizeof(T), ptr, size);

        auto t_ptr = reinterpret_cast<T*>(ptr);
        auto t_size = size / sizeof(T);

        if (auto it = params.find("offset"); it != params.end())
        {
            auto offset = std::stoull((*it).value);
            if (offset > t_size)
                throw std::runtime_error("offset is larger than the region size.");
            t_ptr += offset;
            t_size -= offset;
        }

        if (auto it = params.find("size"); it != params.end())
        {
            auto new_size = std::stoull((*it).value);
            if (new_size > t_size)
                throw std::runtime_error("size is larger than the region size.");
            t_size = new_size;
        }

        // Return a span of T.
        return std::span<T>{t_ptr, t_size};
    }

    // template<GenericPointer T>
    // using cuda_region = region<T, emu::cuda::location::cuda_t>;



} // namespace sardine
