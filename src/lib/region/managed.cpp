#include <sardine/region/managed.hpp>
#include <sardine/error.hpp>

#include <emu/pointer.hpp>
#include <emu/string.hpp>
#include <emu/managed_object.hpp>

#include <string>
#include <charconv>

namespace sardine::region
{

    managed::shared_memory& managed_t::shm() const {
        return *shm_;
    }

    managed::segment_manager& managed_t::segment_manager() const {
        return *shm_->get_segment_manager();
    }

    managed::named_range managed_t::named() const {
        return managed::named_range(shm_.get());
    }

namespace managed
{

    struct memory_handle : emu::managed_object<std::string, shared_memory>
    {
        using base_t = emu::managed_object<std::string, shared_memory>;
        using base_t::s_value_type;
        friend base_t;

        memory_handle() = default;
        memory_handle(const memory_handle&) = delete;
        memory_handle& operator=(const memory_handle&) = delete;
        memory_handle(memory_handle&&) = delete;
        memory_handle& operator=(memory_handle&&) = delete;
        ~memory_handle() = default;

        static auto open(const std::string& name) -> s_value_type {
            return try_emplace_invoke(name, [s = name] {
                return new shared_memory(bi::open_only, s.c_str());
            }).first;
        }

        static auto create(const std::string& name, size_t size) -> s_value_type {
            return try_emplace_invoke(name, [s = name, size] {
                return new shared_memory(bi::create_only, s.c_str(), size);
            }).first;
        }

        static auto open_or_create(const std::string& name, size_t size) -> s_value_type {
            return try_emplace_invoke(name, [s = name, size] {
                return new shared_memory(bi::open_or_create, s.c_str(), size);
            }).first;
        }

    };


    managed_t open(std::string name) {
        return {managed::memory_handle::open(name), std::move(name)};
    }

    managed_t create(std::string name, std::size_t file_size) {
        return {managed::memory_handle::create(name, file_size), std::move(name)};
    }

    managed_t open_or_create(std::string name, std::size_t file_size) {
        return {managed::memory_handle::open_or_create(name, file_size), std::move(name)};
    }

    issuer::issuer(std::string shm_name, char_ptr_owner entity_name, size_t shm_size, size_t offset)
        : shm_name(std::move(shm_name))
        , entity_name(std::move(entity_name))
        , offset(offset)
        , shm_size(shm_size)
    {}

    json::object issuer::make_data_manifest(size_t entity_size) const {
        return manifest::create_shm_data_manifest(shm_name, entity_name, shm_size, entity_size, offset);
    }

    std::string_view issuer::scheme() const {
        return managed::manifest_scheme;
    }

    json::object issuer::make_pointer_impl() const {
        return json::object{
            {scheme_key, scheme()},
            {path_key, shm_name},
            {shm_size_key, shm_size},
            {entity_key, json::bj::value_from(entity_name)},
            {offset_key, offset}
        };
    }

    json::result< pointer > tag_invoke( const json::try_value_to_tag< pointer >&, const json::value& jv) {
        const auto path        = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_INTERNAL(jv, path_key,     std::string);
        const auto shm_size    = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_INTERNAL(jv, shm_size_key, size_t);
        const auto entity_name = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_INTERNAL(jv, entity_key,   char_ptr_owner);

        return pointer{.region = open_or_create(path, shm_size), .entity_name = entity_name};
    }

} // namespace managed

} // namespace sardine::region
