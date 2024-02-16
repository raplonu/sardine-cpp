#include <sardine/region/host/manager.hpp>
#include <sardine/utility.hpp>

namespace sardine::object
{

    manager& manager::instance() {
        static manager obj;
        return obj;
    }

    shared_memory_t& manager::open(std::string name) {
        return find_or_emplace(static_cast<base&>(*this), name, [s = name.c_str()] {
            return shared_memory_t(boost::interprocess::open_only, s, boost::interprocess::read_write);
        })->second;
    }

    shared_memory_t& manager::create(std::string name, std::size_t file_size) {
        return emplace_or_throw(static_cast<base&>(*this), name, [s = name.c_str(), file_size] {
            auto res = shared_memory_t(boost::interprocess::create_only, s, boost::interprocess::read_write);
            res.truncate(file_size);
            return res;
        })->second;
    }

    shared_memory_t& manager::open_or_create(std::string name, std::size_t file_size) {
        return find_or_emplace(static_cast<base&>(*this), name, [s = name.c_str(), file_size] {
            auto res = shared_memory_t(boost::interprocess::open_or_create, s, boost::interprocess::read_write);
            res.truncate(file_size);
            return res;
        })->second;
    }

    shared_memory_t& manager::at(const std::string& name) {
        return base::at(name);
    }

} // namespace sardine::object
