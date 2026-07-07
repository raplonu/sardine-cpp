#pragma once

#include <sardine/type.hpp>
#include <sardine/utility.hpp>
#include <sardine/type/json.hpp>
#include <sardine/memory/factory.hpp>
#include <sardine/region/host/utility.hpp>
#include <sardine/mapping_descriptor/interface.hpp>

#include <emu/tensor_traits.hpp>

#include <boost/uuid/uuid_io.hpp>

#include <filesystem>

namespace sardine::region::host
{
    namespace fs = std::filesystem;

    inline constexpr auto manifest_scheme = "host";

    container_b open_shm(cstring_view name, bool read_only = false);

    container_b create_shm(cstring_view name, size_t size, bool read_only = false);

    container_b open_or_create_shm(cstring_view name, size_t size, bool read_only = false);

    template<typename T>
    container<T> open_shm(cstring_view name, bool read_only = false) {
        return emu::as_t<T>(open_shm(name, read_only));
    }

    template<typename T>
    container<T> create_shm(cstring_view name, size_t size, bool read_only = false) {
        return emu::as_t<T>(create_shm(name, size * sizeof(T), read_only));
    }

    template<typename T>
    container<T> open_or_create_shm(cstring_view name, size_t size, bool read_only = false) {
        return emu::as_t<T>(open_or_create_shm(name, size * sizeof(T), read_only));
    }

    container_b open_file(const fs::path& path, bool read_only = false);

    container_b create_file(const fs::path& path, size_t size, bool read_only = false);

    container_b open_or_create_file(const fs::path& path, size_t size, bool read_only = false);

    template<typename T>
    container<T> open_file(const fs::path& path, bool read_only = false) {
        return emu::as_t<T>(open_file(path, read_only));
    }

    template<typename T>
    container<T> create_file(const fs::path& path, size_t size, bool read_only = false) {
        return emu::as_t<T>(create_file(path, size * sizeof(T), read_only));
    }

    template<typename T>
    container<T> open_or_create_file(const fs::path& path, size_t size, bool read_only = false) {
        return emu::as_t<T>(open_or_create_file(path, size * sizeof(T), read_only));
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

    // result<container_b> bytes_from_manifest(const json::object& manifest, const claim_info& info);

namespace manifest
{
    json::object create_shm_data_manifest(string_view shm_name, size_t total_size, size_t offset = 0);

    json::object create_file_data_manifest(string_view file_path, size_t total_size, size_t offset = 0);

    json::object create_local_data_manifest(uuid tag, size_t total_size, size_t offset = 0);

} // namespace manifest

    struct shm_issuer : memory::issuer
    {
        string name;
        optional<size_t> shm_size;
        size_t offset;

        shm_issuer(string name, optional<size_t> shm_size = nullopt, size_t offset = 0);

        json::object make_data_manifest(size_t byte_size) const override;

        string_view scheme() const override;
    };

    struct file_issuer : memory::issuer
    {
        fs::path path;
        optional<size_t> file_size;
        size_t offset;

        file_issuer(fs::path path, optional<size_t> file_size = nullopt, size_t offset = 0);

        json::object make_data_manifest(size_t byte_size) const override;

        string_view scheme() const override;
    };

    struct local_issuer : memory::issuer
    {
        optional<uuid> tag;
        optional<size_t> size;
        size_t offset;

        local_issuer(optional<size_t> size = nullopt, size_t offset = 0);

        local_issuer(uuid tag, optional<size_t> size = nullopt, size_t offset = 0);

        json::object make_data_manifest(size_t byte_size) const override;

        string_view scheme() const override;
    };

} // namespace sardine::region::host
