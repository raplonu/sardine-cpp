#include <sardine/ipc/json.hpp>

#include <sardine/type/json.hpp>
#include <sardine/ipc/managed_shm.hpp>
#include <sardine/utility.hpp>

namespace sardine::ipc
{

    JsonManager &JsonManager::instance()
    {
        static JsonManager obj;
        return obj;
    }

    json_handle JsonManager::open(std::string name) {
        return find_or_emplace(*this, name, [&name] {
            auto &shm = ManagedSHMManager::instance().open(name);

            shm_allocator alloc(shm.get_segment_manager());
            auto *json = shm.find<shm_json>("json").first;

            return json_handle{json, alloc};;
        })->second;
    }

    json_handle JsonManager::create(std::string name, std::size_t file_size) {
        return emplace_or_throw(*this, name, [&name, file_size] {

            auto &shm = ManagedSHMManager::instance().create(name, file_size);

            shm_allocator alloc(shm.get_segment_manager());
            auto* json = shm.construct<shm_json>("json")(jsoncons::json_object_arg, jsoncons::semantic_tag::none, alloc);

            return json_handle{json, alloc};
        })->second;
    }

    json_handle JsonManager::open_or_create(std::string name, std::size_t file_size) {
        return find_or_emplace(*this, name, [&name, file_size] {

            auto &shm = ManagedSHMManager::instance().open_or_create(name, file_size);

            shm_allocator alloc(shm.get_segment_manager());
            auto *json = shm.find_or_construct<shm_json>("json")(jsoncons::json_object_arg, jsoncons::semantic_tag::none, alloc);

            return json_handle{json, alloc};;
        })->second;
    }

} // namespace sardine::ipc
