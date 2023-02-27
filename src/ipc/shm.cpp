#include <sardine/ipc/shm.hpp>
#include <sardine/utility.hpp>

namespace sardine::ipc
{

    SHMManager& SHMManager::instance() {
        static SHMManager obj;
        return obj;
    }

    shared_memory_object& SHMManager::open(std::string name) {
        return find_or_emplace(*this, name, [&name] {
            return shared_memory_object(boost::interprocess::open_only, name.c_str(), boost::interprocess::read_write);
        })->second;
    }

    shared_memory_object& SHMManager::create(std::string name, std::size_t file_size) {
        return emplace_or_throw(*this, name, [&name, file_size] {
            auto res = shared_memory_object(boost::interprocess::create_only, name.c_str(), boost::interprocess::read_write);
            res.truncate(file_size);
            return res;
        })->second;
    }

    shared_memory_object& SHMManager::open_or_create(std::string name, std::size_t file_size) {
        return find_or_emplace(*this, name, [&name, file_size] {
            auto res = shared_memory_object(boost::interprocess::open_or_create, name.c_str(), boost::interprocess::read_write);
            res.truncate(file_size);
            return res;
        })->second;
    }

} // namespace sardine::ipc
