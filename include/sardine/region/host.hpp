#pragma once

#include <sardine/type.hpp>
#include <sardine/manifest.hpp>
#include <sardine/package/interface.hpp>
#include <sardine/type/json.hpp>
#include <sardine/region/host/utility.hpp>
#include <sardine/mapping_descriptor/interface.hpp>
#include <sardine/mapping_descriptor/type_mapper.hpp>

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

    template<typename T>
    json::object shm_create_manifest_of_scalar(string_view shm_name, size_t total_size = sizeof(T)) {
        return json::object{
            {scheme_key, manifest_scheme},
            {data_key, {
                {path_key, shm_name},
                {kind_key, json::bj::value_from(ressource_kind::shm)},
                {offset_key, 0},
                {size_key, total_size}
            }},
            {mapping_key, {
                {extent_key, json::array{}},
                {stride_key, json::array{}},
                {data_type_key, json::bj::value_from(emu::dlpack::data_type_ext<T>)},
                {offset_key, 0},
                {is_const_key, false}
            }}
        };
    }

namespace manifest
{
    inline json::object create_shm_data_manifest(string_view shm_name, size_t total_size) {
        return json::object{
            {path_key, shm_name},
            {kind_key, json::bj::value_from(ressource_kind::shm)},
            {offset_key, 0},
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

    template<typename T>
    inline json::object create_shm_manifest(
        string_view shm_name,
        std::vector<size_t> extents = {},
        std::vector<size_t> strides = {},
        size_t offset = 0,
        bool is_const = false
    ) {
        return json::object{
            {scheme_key, manifest_scheme},
            {data_key, create_shm_data_manifest(shm_name, emu::required_span_size(extents, strides) * sizeof(T))},
            {mapping_key, sardine::manifest::create_mapping_manifest(make_mapping_descriptor<T>(extents, strides, offset, is_const))}
        };
    }

    template<typename T>
    inline json::object create_file_manifest(
        string_view file_path,
        std::vector<size_t> extents = {},
        std::vector<size_t> strides = {},
        size_t offset = 0,
        bool is_const = false
    ) {
        return json::object{
            {scheme_key, manifest_scheme},
            {data_key, create_file_data_manifest(file_path, emu::required_span_size(extents, strides) * sizeof(T))},
            {mapping_key, sardine::manifest::create_mapping_manifest(make_mapping_descriptor<T>(extents, strides, offset, is_const))}
        };
    }

    inline json::object make_shm_manifest(
        const manifest_request_ref& manifest_request,
        string_view shm_name
    ) {
        const auto& mapping = manifest_request.mapping();

        return json::object{
            {scheme_key, manifest_scheme},
            {data_key, create_shm_data_manifest(shm_name, mapping.required_span_size() * mapping.item_size())},
            {payload_key, manifest_request.value_manifest()},
            {mapping_key, sardine::manifest::create_mapping_manifest(mapping)}
        };
    }

} // namespace manifest

    struct shm_factory
    {
        std::string name;
        size_t offset = 0;

        jso::object operator()(const interface::mapping_descriptor& mapping) const {
            return json::object{
                {scheme_key, manifest_scheme},
                {data_key, manifest::create_shm_data_manifest(name, mapping.required_span_size() * mapping.item_size())}
            };
        }
    };

} // namespace sardine::region::host
