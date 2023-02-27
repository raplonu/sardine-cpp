#pragma once

#include <sardine/type/semaphore.hpp>

#include <string>
#include <unordered_map>

namespace sardine::ipc
{

    struct NamedSemaphoreManager : std::unordered_map<std::string, named_semaphore>
    {
        using Base = std::unordered_map<std::string, named_semaphore>;

        static NamedSemaphoreManager &instance();

    private:
        NamedSemaphoreManager() = default;

    public:
        NamedSemaphoreManager(const NamedSemaphoreManager &) = delete;
        NamedSemaphoreManager(NamedSemaphoreManager &&) = delete;

        named_semaphore& open(std::string name);
        named_semaphore& create(std::string name, unsigned int initial_count);
        named_semaphore& open_or_create(std::string name, unsigned int initial_count);
    };


} // namespace sardine::ipc
