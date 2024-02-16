#pragma once

#include <sardine/managed.hpp>
#include <sardine/managed/shared_memory.hpp>

#include <emu/cstring_view.hpp>
#include <emu/unordered_map.hpp>
#include <emu/optional.hpp>

#include <string>
#include <cstddef>

namespace sardine::managed
{

    struct manager : protected emu::unordered_map<std::string, shared_memory>
    {
        using base = emu::unordered_map<std::string, shared_memory>;

        static manager& instance();

    private:
        manager() = default;

    public:
        manager(const manager&) = delete;
        manager(manager&&) = delete;

        managed_t open(std::string name);
        managed_t create(std::string name, std::size_t file_size);
        managed_t open_or_create(std::string name, std::size_t file_size);

        managed_t at(emu::cstring_view name);

        emu::optional<shm_handle> find_handle(const std::byte* ptr);
    };

} // namespace sardine::managed
