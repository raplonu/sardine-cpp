#pragma once

#include <sardine/argument/base.hpp>
#include <sardine/type/host_region.hpp>

#include <string>
#include <unordered_map>

namespace sardine::ipc
{

    struct HostMappedRegionManager : std::unordered_map<std::string, host_mapped_region>
    {
        using Base = std::unordered_map<std::string, host_mapped_region>;

        static HostMappedRegionManager &instance();

    private:
        HostMappedRegionManager() = default;

    public:
        HostMappedRegionManager(const HostMappedRegionManager &) = delete;
        HostMappedRegionManager(HostMappedRegionManager &&) = delete;

        host_mapped_region& open(std::string name);
        host_mapped_region& create(std::string name, std::size_t size);
        host_mapped_region& open_or_create(std::string name, std::size_t size);
    };


} // namespace sardine::ipc
