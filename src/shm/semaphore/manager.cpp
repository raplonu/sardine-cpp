#include <sardine/shm/semaphore/manager.hpp>
#include <sardine/utility.hpp>

namespace sardine::shm::semaphore
{

    manager& manager::instance() {
        static manager obj;
        return obj;
    }

    semaphore_t& manager::open(std::string name) {
        return find_or_emplace(static_cast<base&>(*this), name, [s = name.c_str()] {
            return std::forward_as_tuple(boost::interprocess::open_only, s);
        })->second;
    }

    semaphore_t& manager::create(std::string name, unsigned int initial_count) {
        return emplace_or_throw(static_cast<base&>(*this), name, [s = name.c_str(), initial_count] {
            return std::forward_as_tuple(boost::interprocess::create_only, s, initial_count);
        })->second;
    }

    semaphore_t& manager::open_or_create(std::string name, unsigned int initial_count) {
        return find_or_emplace(static_cast<base&>(*this), name, [s = name.c_str(), initial_count] {
            return std::forward_as_tuple(boost::interprocess::open_or_create, s, initial_count);
        })->second;
    }

    semaphore_t& manager::at(const std::string& name) {
        return base::at(name);
    }

} // namespace sardine::shm::semaphore
