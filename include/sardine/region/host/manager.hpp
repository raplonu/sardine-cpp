#pragma once

#include <sardine/region/host/utility.hpp>

#include <emu/cstring_view.hpp>
#include <emu/unordered_map.hpp>
#include <emu/optional.hpp>

#include <string>

namespace sardine::region::host
{

    struct manager : protected emu::unordered_map<std::string, handle>
    {
        using base = emu::unordered_map<std::string, handle>;

        static manager &instance();

    private:
        manager() = default;

    public:
        manager(const manager &) = delete;
        manager(manager &&) = delete;

        view_b open(std::string name);
        view_b create(std::string name, std::size_t size);
        view_b open_or_create(std::string name, std::size_t size);

        view_b at(emu::cstring_view name);

        emu::optional<shm_handle> find_handle(const std::byte* ptr);
    };

} // namespace sardine::region::host
