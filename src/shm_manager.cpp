#include <sardine/ipc/shm_manager.hpp>

namespace sardine
{

    // fps::Object FPSResource::create(std::string name) {
    //     return Base::emplace(name, fps::create(name)).first->second;
    // }

    // fps::Object FPSResource::at(std::string name) {
    //     if(Base::contains(name))
    //         return Base::at(name);
    //     else
    //         return Base::emplace(name, fps::open(name)).first->second;
    // }

    // cacao::Array& CacaoResource::create(std::string name, emu::span_t<const std::size_t> shape, std::size_t buffer_nb, cacao::type_t type, int location) {
    //     return Base::emplace(name, cacao::create(name, shape, buffer_nb, type, location)).first->second;
    // }

    // cacao::Array& CacaoResource::at(std::string name) {
    //     if(Base::contains(name))
    //         return Base::at(name);
    //     else
    //         return Base::emplace(name, cacao::open(name)).first->second;
    // }

    shared_memory_object& SharedMemoryResource::create(std::string name, std::size_t file_size) {
        auto& res = Base::emplace(std::piecewise_construct,
              std::forward_as_tuple(name),
              std::forward_as_tuple(boost::interprocess::create_only, name.c_str(), boost::interprocess::read_write)).first->second;

        res.truncate(file_size);

        return res;
    }

    shared_memory_object& SharedMemoryResource::open_or_create(std::string name, std::size_t file_size) {
        auto pair = Base::emplace(std::piecewise_construct,
              std::forward_as_tuple(name),
              std::forward_as_tuple(boost::interprocess::open_or_create, name.c_str(), boost::interprocess::read_write));

        auto& res = pair.first->second;

        if (pair.second)
            res.truncate(file_size);

        return res;
    }

    shared_memory_object& SharedMemoryResource::at(std::string name) {
        if(Base::contains(name))
            return Base::at(name);
        else
            return Base::emplace(std::piecewise_construct,
              std::forward_as_tuple(name),
              std::forward_as_tuple(boost::interprocess::open_only, name.c_str(), boost::interprocess::read_write)).first->second;
    }

    managed_shared_memory& ManagedSHMResource::create(std::string name, std::size_t file_size) {
        return Base::emplace(std::piecewise_construct,
              std::forward_as_tuple(name),
              std::forward_as_tuple(boost::interprocess::create_only, name.c_str(), file_size)).first->second;
    }

    managed_shared_memory& ManagedSHMResource::open_or_create(std::string name, std::size_t file_size) {
        return Base::emplace(std::piecewise_construct,
              std::forward_as_tuple(name),
              std::forward_as_tuple(boost::interprocess::open_or_create, name.c_str(), file_size)).first->second;
    }

    managed_shared_memory& ManagedSHMResource::at(std::string name) {
        if(Base::contains(name))
            return Base::at(name);
        else
            return Base::emplace(std::piecewise_construct,
              std::forward_as_tuple(name),
              std::forward_as_tuple(boost::interprocess::open_only, name.c_str())).first->second;
    }

    json_handle JsonResource::create(std::string name, std::size_t file_size) {
        auto& shm = SHMManager::instance().mshm.create(name, file_size);

        shm_allocator alloc(shm.get_segment_manager());

        auto* json = shm.construct<shm_json>("json")(jsoncons::json_object_arg, jsoncons::semantic_tag::none, alloc);
        json_handle res{json, alloc};
        Base::emplace(name, res);
        return res;
    }

    json_handle JsonResource::open_or_create(std::string name, std::size_t file_size) {
        auto& shm = SHMManager::instance().mshm.open_or_create(name, file_size);

        shm_allocator alloc(shm.get_segment_manager());

        auto* json = shm.find_or_construct<shm_json>("json")(jsoncons::json_object_arg, jsoncons::semantic_tag::none, alloc);
        json_handle res{json, alloc};
        Base::emplace(name, res);
        return res;
    }

    json_handle JsonResource::at(std::string name) {
        if(Base::contains(name))
            return Base::at(name);
        else{
            auto& shm = SHMManager::instance().mshm.at(name);

            shm_allocator alloc(shm.get_segment_manager());

            auto* json = shm.find<shm_json>("json").first;
            json_handle res{json, alloc};
            Base::emplace(name, res);
            return res;
        }
    }

    SHMManager& SHMManager::instance() {
        static SHMManager obj;
        return obj;
    }


} // namespace sardine
