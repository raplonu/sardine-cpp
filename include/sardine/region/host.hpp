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

/// @file
/// Host memory region API: POSIX shared memory (shm), file-backed mmap (file),
/// and anonymous process-local heap memory (local).
///
/// Each backend exposes three operations:
///   - open            — attach to an existing region
///   - create          — create a new region (fails if already exists for shm)
///   - open_or_create  — attach if exists, otherwise create
///
/// Byte-level overloads take a raw byte count; typed template overloads
/// (container<T>) multiply by sizeof(T) automatically.
///
/// Regions are reference-counted internally: multiple calls with the same
/// identifier return the same mapping until the last reference is released.

namespace sardine::region::host
{
    namespace fs = std::filesystem;

    inline constexpr auto manifest_scheme = "host";

    // -------------------------------------------------------------------------
    // shm — POSIX named shared memory
    // -------------------------------------------------------------------------

    /// @brief Attaches to an existing POSIX shared memory segment.
    /// @param name  POSIX shm name (must start with '/').
    /// @param read_only  Open in read-only mode.
    container_b open_shm(cstring_view name, bool read_only = false);

    /// @brief Creates a new POSIX shared memory segment of @p size bytes.
    /// @param name  POSIX shm name (must start with '/').
    /// @param size  Size in bytes.
    /// @param read_only  Open in read-only mode.
    container_b create_shm(cstring_view name, size_t size, bool read_only = false);

    /// @brief Attaches to or creates a POSIX shared memory segment.
    /// @param name  POSIX shm name (must start with '/').
    /// @param size  Size in bytes (used only when creating).
    /// @param read_only  Open in read-only mode.
    container_b open_or_create_shm(cstring_view name, size_t size, bool read_only = false);

    /// @brief Typed open: attaches to an existing shm segment as container<T>.
    template<typename T>
    container<T> open_shm(cstring_view name, bool read_only = false) {
        return emu::as_t<T>(open_shm(name, read_only));
    }

    /// @brief Typed create: allocates @p size elements of T in a new shm segment.
    template<typename T>
    container<T> create_shm(cstring_view name, size_t size, bool read_only = false) {
        return emu::as_t<T>(create_shm(name, size * sizeof(T), read_only));
    }

    /// @brief Typed open_or_create: attaches to or creates a shm segment for @p size elements of T.
    template<typename T>
    container<T> open_or_create_shm(cstring_view name, size_t size, bool read_only = false) {
        return emu::as_t<T>(open_or_create_shm(name, size * sizeof(T), read_only));
    }

    // -------------------------------------------------------------------------
    // file — file-backed memory-mapped region
    // -------------------------------------------------------------------------

    /// @brief Attaches to an existing file-backed mmap region.
    /// @param path  Path to the file.
    /// @param read_only  Open in read-only mode.
    container_b open_file(const fs::path& path, bool read_only = false);

    /// @brief Creates a file-backed mmap region of @p size bytes, truncating the file.
    /// @param path  Path to the file (created if absent).
    /// @param size  Size in bytes.
    /// @param read_only  Open in read-only mode.
    container_b create_file(const fs::path& path, size_t size, bool read_only = false);

    /// @brief Attaches to or creates a file-backed mmap region.
    /// @param path  Path to the file.
    /// @param size  Size in bytes (used only when creating).
    /// @param read_only  Open in read-only mode.
    container_b open_or_create_file(const fs::path& path, size_t size, bool read_only = false);

    /// @brief Typed open: attaches to an existing file region as container<T>.
    template<typename T>
    container<T> open_file(const fs::path& path, bool read_only = false) {
        return emu::as_t<T>(open_file(path, read_only));
    }

    /// @brief Typed create: allocates @p size elements of T in a new file region.
    template<typename T>
    container<T> create_file(const fs::path& path, size_t size, bool read_only = false) {
        return emu::as_t<T>(create_file(path, size * sizeof(T), read_only));
    }

    /// @brief Typed open_or_create: attaches to or creates a file region for @p size elements of T.
    template<typename T>
    container<T> open_or_create_file(const fs::path& path, size_t size, bool read_only = false) {
        return emu::as_t<T>(open_or_create_file(path, size * sizeof(T), read_only));
    }

    // -------------------------------------------------------------------------
    // local — anonymous process-local heap memory
    // -------------------------------------------------------------------------

    /// @brief Attaches to an existing local memory region by tag.
    /// @param tag  UUID identifying the region within this process.
    container_b open_local(uuid tag);

    /// @brief Creates a new local memory region of @p size bytes.
    /// @param tag   UUID identifying the region within this process.
    /// @param size  Size in bytes.
    container_b create_local(uuid tag, size_t size);

    /// @brief Attaches to or creates a local memory region.
    /// @param tag   UUID identifying the region within this process.
    /// @param size  Size in bytes (used only when creating; must match if region exists).
    container_b open_or_create_local(uuid tag, size_t size);

    /// @brief Typed open: attaches to an existing local region as container<T>.
    template<typename T>
    container<T> open_local(uuid tag) {
        return emu::as_t<T>(open_local(tag));
    }

    /// @brief Typed create: allocates @p size elements of T in a new local region.
    template<typename T>
    container<T> create_local(uuid tag, size_t size) {
        return emu::as_t<T>(create_local(tag, size * sizeof(T)));
    }

    /// @brief Typed open_or_create: attaches to or creates a local region for @p size elements of T.
    template<typename T>
    container<T> open_or_create_local(uuid tag, size_t size) {
        return emu::as_t<T>(open_or_create_local(tag, size * sizeof(T)));
    }

    // result<container_b> bytes_from_manifest(const json::object& manifest, const claim_info& info);

namespace manifest
{
    /// @brief Builds a JSON manifest describing a shm-backed data segment.
    json::object create_shm_data_manifest(string_view shm_name, size_t total_size, size_t offset = 0);

    /// @brief Builds a JSON manifest describing a file-backed data segment.
    json::object create_file_data_manifest(string_view file_path, size_t total_size, size_t offset = 0);

    /// @brief Builds a JSON manifest describing a local (anonymous) data segment.
    json::object create_local_data_manifest(uuid tag, size_t total_size, size_t offset = 0);

} // namespace manifest

    /// @brief Issuer that allocates data in a POSIX shared memory segment.
    struct shm_issuer : memory::issuer
    {
        string name;           ///< POSIX shm name.
        optional<size_t> shm_size; ///< Fixed shm size; defaults to the data byte size when unset.
        size_t offset;         ///< Byte offset into the shm segment.

        shm_issuer(string name, optional<size_t> shm_size = nullopt, size_t offset = 0);

        json::object make_data_manifest(size_t byte_size) const override;

        string_view scheme() const override;
    };

    /// @brief Issuer that allocates data in a file-backed mmap region.
    struct file_issuer : memory::issuer
    {
        fs::path path;             ///< Path to the backing file.
        optional<size_t> file_size; ///< Fixed file size; defaults to the data byte size when unset.
        size_t offset;             ///< Byte offset into the file.

        file_issuer(fs::path path, optional<size_t> file_size = nullopt, size_t offset = 0);

        json::object make_data_manifest(size_t byte_size) const override;

        string_view scheme() const override;
    };

    /// @brief Issuer that allocates data in an anonymous process-local heap region.
    struct local_issuer : memory::issuer
    {
        optional<uuid> tag;    ///< UUID identifying the region; generated on make_data_manifest if unset.
        optional<size_t> size; ///< Fixed region size; defaults to the data byte size when unset.
        size_t offset;         ///< Byte offset into the region.

        /// @brief Constructs a local issuer with an auto-generated tag.
        local_issuer(optional<size_t> size = nullopt, size_t offset = 0);

        /// @brief Constructs a local issuer with a specific tag.
        local_issuer(uuid tag, optional<size_t> size = nullopt, size_t offset = 0);

        json::object make_data_manifest(size_t byte_size) const override;

        string_view scheme() const override;
    };

} // namespace sardine::region::host
