#pragma once

#include <sardine/type/managed_shm.hpp>

#include <string>
#include <unordered_map>

namespace sardine::ipc
{

    struct ManagedSHMManager : std::unordered_map<std::string, managed_shared_memory>
    {
        using Base = std::unordered_map<std::string, managed_shared_memory>;

        static ManagedSHMManager& instance();

    private:
        ManagedSHMManager() = default;

    public:
        ManagedSHMManager(const ManagedSHMManager&) = delete;
        ManagedSHMManager(ManagedSHMManager&&) = delete;

        managed_shared_memory& open(std::string name);
        managed_shared_memory& create(std::string name, std::size_t file_size);
        managed_shared_memory& open_or_create(std::string name, std::size_t file_size);
    };

} // namespace sardine::ipc
