#include <sardine/ipc/managed_shm.hpp>
#include <sardine/utility.hpp>

namespace sardine::ipc
{

    ManagedSHMManager& ManagedSHMManager::instance() {
        static ManagedSHMManager obj;
        return obj;
    }

    managed_shared_memory& ManagedSHMManager::open(std::string name) {
        return find_or_emplace(*this, name, [&name] {
            return managed_shared_memory(boost::interprocess::open_only, name.c_str());
        })->second;
    }

    managed_shared_memory& ManagedSHMManager::create(std::string name, std::size_t file_size) {
        return emplace_or_throw(*this, name, [&name, file_size] {
            return managed_shared_memory(boost::interprocess::create_only, name.c_str(), file_size);
        })->second;
    }

    managed_shared_memory& ManagedSHMManager::open_or_create(std::string name, std::size_t file_size) {
        return find_or_emplace(*this, name, [&name, file_size] {
            return managed_shared_memory(boost::interprocess::open_or_create, name.c_str(), file_size);
        })->second;
    }

} // namespace sardine::ipc
