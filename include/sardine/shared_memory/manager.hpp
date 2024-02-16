#pragma once

#include <sardine/shared_memory.hpp>

#include <string>
#include <unordered_map>

namespace sardine::object
{

    struct manager : private std::unordered_map<std::string, shared_memory_t>
    {
        using base = std::unordered_map<std::string, shared_memory_t>;

        static manager& instance();

    private:
        manager() = default;

    public:
        manager(const manager&) = delete;
        manager(manager&&) = delete;

        shared_memory_t& open(std::string name);
        shared_memory_t& create(std::string name, std::size_t file_size);
        shared_memory_t& open_or_create(std::string name, std::size_t file_size);

        shared_memory_t& at(const std::string& name);
    };

} // namespace sardine::object
