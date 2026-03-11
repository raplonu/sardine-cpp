#pragma once

#include <sardine/type.hpp>
#include <sardine/type/json.hpp>
#include <sardine/memory/factory.hpp>
#include <sardine/region/host/utility.hpp>
#include <sardine/mapping_descriptor/interface.hpp>

#include <emu/tensor_traits.hpp>

#include <filesystem>

namespace sardine::region::host
{
    namespace fs = std::filesystem;

    inline constexpr auto manifest_scheme = "host";

    container_b open_shm(string name, bool read_only = false);

    container_b create_shm(string name, size_t size, bool read_only = false);

    container_b open_or_create_shm(string name, size_t size, bool read_only = false);

    template<typename T>
    container<T> open_shm(string name, bool read_only = false) {
        return emu::as_t<T>(open_shm(std::move(name), read_only));
    }

    template<typename T>
    container<T> create_shm(string name, size_t size, bool read_only = false) {
        return emu::as_t<T>(create_shm(std::move(name), size * sizeof(T), read_only));
    }

    template<typename T>
    container<T> open_or_create_shm(string name, size_t size, bool read_only = false) {
        return emu::as_t<T>(open_or_create_shm(std::move(name), size * sizeof(T), read_only));
    }

    container_b open_file(fs::path path, bool read_only = false);

    container_b create_file(fs::path path, size_t size, bool read_only = false);

    container_b open_or_create_file(fs::path path, size_t size, bool read_only = false);

    template<typename T>
    container<T> open_file(fs::path path, bool read_only = false) {
        return emu::as_t<T>(open_file(std::move(path), read_only));
    }

    template<typename T>
    container<T> create_file(fs::path path, size_t size, bool read_only = false) {
        return emu::as_t<T>(create_file(std::move(path), size * sizeof(T), read_only));
    }

    template<typename T>
    container<T> open_or_create_file(fs::path path, size_t size, bool read_only = false) {
        return emu::as_t<T>(open_or_create_file(std::move(path), size * sizeof(T), read_only));
    }

    container_b open_local(uuid tag);

    container_b create_local(uuid tag, size_t size);

    container_b open_or_create_local(uuid tag, size_t size);

     template<typename T>
    container<T> open_local(uuid tag) {
        return emu::as_t<T>(open_local(tag));
    }

    template<typename T>
    container<T> create_local(uuid tag, size_t size) {
        return emu::as_t<T>(create_local(tag, size * sizeof(T)));
    }

    template<typename T>
    container<T> open_or_create_local(uuid tag, size_t size) {
        return emu::as_t<T>(open_or_create_local(tag, size * sizeof(T)));
    }

    result<container_b> bytes_from_manifest(const json::object& manifest, const request_info& info);

namespace manifest
{
    inline json::object create_shm_data_manifest(string_view shm_name, size_t total_size, size_t offset = 0) {
        return json::object{
            {path_key, shm_name},
            {kind_key, json::bj::value_from(ressource_kind::shm)},
            {offset_key, offset},
            {size_key, total_size}
        };
    }

    inline json::object create_file_data_manifest(string_view file_path, size_t total_size) {
        return json::object{
            {path_key, file_path},
            {kind_key, json::bj::value_from(ressource_kind::file)},
            {offset_key, 0},
            {size_key, total_size}
        };
    }

} // namespace manifest

    struct shm_factory : memory::factory
    {
        string name;
        size_t offset;

        shm_factory(string name, size_t offset = 0)
            : name(std::move(name))
            , offset(offset)
        {}

        json::object make_data_manifest(size_t byte_size) const override {
            return manifest::create_shm_data_manifest(name, byte_size, offset);
        }

        string_view scheme() const override {
            return host::manifest_scheme;
        }
    };

} // namespace sardine::region::host
