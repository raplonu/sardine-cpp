#include <sardine/shm/json/manager.hpp>

#include <sardine/shm/json.hpp>
#include <sardine/shm/managed/manager.hpp>
#include <sardine/utility.hpp>

namespace sardine::shm::json
{

    manager& manager::instance()
    {
        static manager obj;
        return obj;
    }

    json_t& manager::open(std::string name) {
        return *find_or_emplace(static_cast<base&>(*this), name, [&name] () -> json_t* {
            auto &shm = shm::managed::manager::instance().open(name);

            return shm.find<json_t>("json").first;

        })->second;
    }

    json_t& manager::create(std::string name, std::size_t file_size) {
        return *emplace_or_throw(static_cast<base&>(*this), name, [&name, file_size] {

            auto &shm = managed::manager::instance().create(name, file_size);

            shm::managed::v_allocator<char> alloc(shm.get_segment_manager());
            return shm.construct<json_t>("json")(jsoncons::json_object_arg, jsoncons::semantic_tag::none, alloc);

        })->second;
    }

    json_t& manager::open_or_create(std::string name, std::size_t file_size) {
        return *find_or_emplace(static_cast<base&>(*this), name, [&name, file_size] {

            auto &shm = managed::manager::instance().open_or_create(name, file_size);

            shm::managed::v_allocator<char> alloc(shm.get_segment_manager());
            return shm.find_or_construct<json_t>("json")(jsoncons::json_object_arg, jsoncons::semantic_tag::none, alloc);
        })->second;
    }

    json_t& manager::at(const std::string& name) {
        return *base::at(name);
    }

} // namespace sardine::shm::json
