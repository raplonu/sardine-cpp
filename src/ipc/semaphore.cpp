#include <sardine/ipc/semaphore.hpp>
#include <sardine/utility.hpp>

namespace sardine::ipc
{

    NamedSemaphoreManager& NamedSemaphoreManager::instance() {
        static NamedSemaphoreManager obj;
        return obj;
    }

    named_semaphore& NamedSemaphoreManager::open(std::string name) {
        return find_or_emplace(*this, name, [&name] {
            return std::forward_as_tuple(boost::interprocess::open_only, name.c_str());
        })->second;
    }

    named_semaphore& NamedSemaphoreManager::create(std::string name, unsigned int initial_count) {
        return emplace_or_throw(*this, name, [&name, initial_count] {
            return std::forward_as_tuple(boost::interprocess::create_only, name.c_str(), initial_count);
        })->second;
    }

    named_semaphore& NamedSemaphoreManager::open_or_create(std::string name, unsigned int initial_count) {
        return find_or_emplace(*this, name, [&name, initial_count] {
            return std::forward_as_tuple(boost::interprocess::open_or_create, name.c_str(), initial_count);
        })->second;
    }

} // namespace sardine::ipc
