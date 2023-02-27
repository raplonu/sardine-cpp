#include <sardine/ipc/host_region.hpp>

#include <sardine/ipc/shm.hpp>
#include <sardine/utility.hpp>

namespace sardine::ipc
{
    HostMappedRegionManager &HostMappedRegionManager::instance()
    {
        static HostMappedRegionManager instance;
        return instance;
    }

    host_mapped_region& HostMappedRegionManager::open(std::string name) {
        return find_or_emplace(*this, name, [&name] {
            auto& shm = SHMManager::instance().open(name);

            return host_mapped_region(shm, boost::interprocess::read_write);
        })->second;
    }

    host_mapped_region& HostMappedRegionManager::create(std::string name, std::size_t file_size) {
        return emplace_or_throw(*this, name, [&name, file_size] {
            auto& shm = SHMManager::instance().create(name, file_size);

            return host_mapped_region(shm, boost::interprocess::read_write);
        })->second;
    }

    host_mapped_region& HostMappedRegionManager::open_or_create(std::string name, std::size_t file_size) {
        return find_or_emplace(*this, name, [&name, file_size] {
            auto& shm = SHMManager::instance().open_or_create(name, file_size);

            return host_mapped_region(shm, boost::interprocess::read_write);
        })->second;
    }

} // namespace sardine::ipc
