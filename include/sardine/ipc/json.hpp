#pragma once

#include <sardine/type/json.hpp>

#include <string>
#include <unordered_map>

namespace sardine::ipc
{

    struct JsonManager : std::unordered_map<std::string, json_handle>
    {
        using Base = std::unordered_map<std::string, json_handle>;

        static JsonManager& instance();

    private:
        JsonManager() = default;

    public:
        JsonManager(const JsonManager&) = delete;
        JsonManager(JsonManager&&) = delete;

        json_handle open(std::string name);
        json_handle create(std::string name, std::size_t file_size);
        json_handle open_or_create(std::string name, std::size_t file_size);
    };

} // namespace sardine::ipc
