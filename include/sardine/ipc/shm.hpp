#pragma once

#include <sardine/type/shm.hpp>

#include <string>
#include <unordered_map>

namespace sardine::ipc
{

    struct SHMManager : std::unordered_map<std::string, shared_memory_object>
    {
        using Base = std::unordered_map<std::string, shared_memory_object>;

        static SHMManager& instance();

    private:
        SHMManager() = default;

    public:
        SHMManager(const SHMManager&) = delete;
        SHMManager(SHMManager&&) = delete;

        shared_memory_object& open(std::string name);
        shared_memory_object& create(std::string name, std::size_t file_size);
        shared_memory_object& open_or_create(std::string name, std::size_t file_size);
    };

} // namespace sardine::ipc
