#include <sardine/region/host.hpp>
#include <sardine/region/host/utility.hpp>
#include <sardine/error.hpp>
#include <sardine/memory_converter.hpp>
#include <sardine/type/json.hpp>

#include <emu/pointer.hpp>
#include <emu/string.hpp>
#include <emu/managed_object.hpp>

// #include <boost/interprocess/detail/os_thread_functions.hpp>
#include <boost/uuid/uuid_io.hpp>

namespace sardine::region::host
{

    struct ressource_identifier {
        string name;
        ressource_kind r_kind;

        constexpr bool operator==(const ressource_identifier& other) const {
            return name == other.name && r_kind == other.r_kind;
        }
    };


    struct memory_handle_base : emu::managed_object<ressource_identifier, memory_handle_base>
    {
        using base_t = emu::managed_object<ressource_identifier, memory_handle_base>;
        using base_t::s_value_type;
        friend base_t;

        memory_handle_base() = default;
        memory_handle_base(const memory_handle_base&) = delete;
        memory_handle_base& operator=(const memory_handle_base&) = delete;
        memory_handle_base(memory_handle_base&&) = delete;
        memory_handle_base& operator=(memory_handle_base&&) = delete;
        virtual ~memory_handle_base() = default;

        virtual span_b bytes() = 0;

        static auto open_shm(cstring_view name, bool /* read_only */) -> s_value_type;
        static auto create_shm(cstring_view name, size_t size, bool /* read_only */) -> s_value_type;
        static auto open_or_create_shm(cstring_view name, size_t size, bool /* read_only */) -> s_value_type;

        static auto open_file(const fs::path& path, bool /* read_only */) -> s_value_type;
        static auto create_file(const fs::path& path, size_t size, bool /* read_only */) -> s_value_type;
        static auto open_or_create_file(const fs::path& path, size_t size, bool /* read_only */) -> s_value_type;

        static auto open_local(uuid tag) -> s_value_type;
        static auto create_local(uuid tag, size_t size) -> s_value_type;
        static auto open_or_create_local(uuid tag, size_t size) -> s_value_type;
    };

    struct mapped_memory_handle : memory_handle_base
    {
        mapped_memory_handle(m_region region)
            : region_(std::move(region))
        {}

        span_b bytes() override {
            return {static_cast<byte*>(region_.get_address()), region_.get_size()};
        }

    private:
        m_region region_;
    };

    struct local_memory_handle : memory_handle_base
    {
        local_memory_handle(size_t size)
            : buffer(std::make_unique<byte[]>(size)), size(size * sizeof(byte))
        {}

        std::unique_ptr<byte[]> buffer;
        size_t size;

        span_b bytes() override {
            return {buffer.get(), size};
        }
    };

    auto memory_handle_base::open_shm(cstring_view name, bool /* read_only */) -> s_value_type {
        return try_emplace_invoke(ressource_identifier{.name = std::string(name), .r_kind = ressource_kind::shm} , [s = name.c_str()] {
            auto res = boost::interprocess::shared_memory_object(boost::interprocess::open_only, s, boost::interprocess::read_write);
            return new mapped_memory_handle(m_region(res, boost::interprocess::read_write));
        }).first;
    }

    auto memory_handle_base::create_shm(cstring_view name, size_t size, bool /* read_only */) -> s_value_type {
        return try_emplace_invoke(ressource_identifier{.name = std::string(name), .r_kind = ressource_kind::shm} , [s = name.c_str(), size] {
            auto res = boost::interprocess::shared_memory_object(boost::interprocess::create_only, s, boost::interprocess::read_write);
            res.truncate(static_cast<boost::interprocess::offset_t>(size));
            return new mapped_memory_handle(m_region(res, boost::interprocess::read_write));
        }).first;
    }

    auto memory_handle_base::open_or_create_shm(cstring_view name, size_t size, bool /* read_only */) -> s_value_type {
        return try_emplace_invoke(ressource_identifier{.name = std::string(name), .r_kind = ressource_kind::shm} , [s = name.c_str(), size] {
            auto res = boost::interprocess::shared_memory_object(boost::interprocess::open_or_create, s, boost::interprocess::read_write);
            res.truncate(static_cast<boost::interprocess::offset_t>(size));
            return new mapped_memory_handle(m_region(res, boost::interprocess::read_write));
        }).first;
    }

    auto memory_handle_base::open_file(const fs::path& path, bool /* read_only */) -> s_value_type {
        auto abs_str = fs::absolute(path).string();
        return try_emplace_invoke(ressource_identifier{.name = abs_str, .r_kind = ressource_kind::file} , [s = abs_str] {
            auto res = boost::interprocess::file_mapping(s.c_str(), boost::interprocess::read_write);
            return new mapped_memory_handle(m_region(res, boost::interprocess::read_write));
        }).first;
    }

    auto memory_handle_base::create_file(const fs::path& path, size_t size, bool /* read_only */) -> s_value_type {
        auto abs_str = fs::absolute(path).string();
        return try_emplace_invoke(ressource_identifier{.name = abs_str, .r_kind = ressource_kind::file} , [s = abs_str, size] {
            {
                std::filebuf fbuf;
                // Open the file in read/write mode, truncating it to zero length if it already exists, and in binary mode.
                fbuf.open(s.c_str(), std::ios_base::in | std::ios_base::out
                                    | std::ios_base::trunc | std::ios_base::binary);
                // Seek to the position size - 1 from the beginning of the file.
                fbuf.pubseekoff(static_cast<std::streamoff>(size) - 1, std::ios_base::beg);
                // actually extend the file; seek alone leaves size at 0, causing mmap EINVAL
                fbuf.sputc(0);
            }
            auto res = boost::interprocess::file_mapping(s.c_str(), boost::interprocess::read_write);
            return new mapped_memory_handle(m_region(res, boost::interprocess::read_write));
        }).first;
    }

    auto memory_handle_base::open_or_create_file(const fs::path& path, size_t size, bool /* read_only */) -> s_value_type {
        auto abs_str = fs::absolute(path).string();
        return try_emplace_invoke(ressource_identifier{.name = abs_str, .r_kind = ressource_kind::file} , [s = abs_str, size] {
            {
                std::filebuf fbuf;
                // Open the file in read/write mode, truncating it to zero length if it already exists, and in binary mode.
                fbuf.open(s.c_str(), std::ios_base::in | std::ios_base::out
                                    | std::ios_base::trunc | std::ios_base::binary);
                // Seek to the position size - 1 from the beginning of the file.
                fbuf.pubseekoff(static_cast<std::streamoff>(size) - 1, std::ios_base::beg);
                // actually extend the file; seek alone leaves size at 0, causing mmap EINVAL
                fbuf.sputc(0);
            }
            auto res = boost::interprocess::file_mapping(s.c_str(), boost::interprocess::read_write);
            return new mapped_memory_handle(m_region(res, boost::interprocess::read_write));
        }).first;
    }

    auto memory_handle_base::open_local(uuid tag) -> s_value_type {
        auto str = to_string(tag);
        return get(ressource_identifier{.name = std::move(str), .r_kind = ressource_kind::local});
    }
    auto memory_handle_base::create_local(uuid tag, size_t size) -> s_value_type {
        auto str = to_string(tag);
        return EMU_UNWRAP_RES_OR_THROW(emplace_or_error_invoke(ressource_identifier{.name = std::move(str), .r_kind = ressource_kind::local} , [size] {
            return new local_memory_handle(size);
        }));
    }
    auto memory_handle_base::open_or_create_local(uuid tag, size_t size) -> s_value_type {
        auto str = to_string(tag);
        auto res = try_emplace_invoke(ressource_identifier{.name = std::move(str), .r_kind = ressource_kind::local} , [size] {
            return new local_memory_handle(size);
        });

        if (!res.second) {
            // The object already exists, check if the size is same.
            //TODO: Check if size needs to be the same or larger than the requested size.
            EMU_TRUE_OR_THROW_WHAT(res.first->bytes().size() == size,
                errc::host_size_mismatch,
                "Size mismatch for local memory: requested {}, actual {}", size, res.first->bytes().size());
        }

        return res.first;
    }

namespace
{

    auto as_container(typename memory_handle_base::s_value_type&& memory_handle) -> container_b {
        auto bytes = memory_handle->bytes();
        return container_b(bytes, emu::capsule(std::move(memory_handle)));
    }

} // namespace

    container_b open_shm(cstring_view name, bool /* read_only */) {
        return as_container(memory_handle_base::open_shm(name, false));
    }

    container_b create_shm(cstring_view name, size_t file_size, bool /* read_only */) {
        return as_container(memory_handle_base::create_shm(name, file_size, false));
    }

    container_b open_or_create_shm(cstring_view name, size_t file_size, bool /* read_only */) {
        return as_container(memory_handle_base::open_or_create_shm(name, file_size, false));
    }

    container_b open_file(const fs::path& path, bool /* read_only */) {
        return as_container(memory_handle_base::open_file(path, false));
    }

    container_b create_file(const fs::path& path, size_t file_size, bool /* read_only */) {
        return as_container(memory_handle_base::create_file(path, file_size, false));
    }

    container_b open_or_create_file(const fs::path& path, size_t file_size, bool /* read_only */) {
        return as_container(memory_handle_base::open_or_create_file(path, file_size, false));
    }

    container_b open_local(uuid tag) {
        return as_container(memory_handle_base::open_local(tag));
    }

     container_b create_local(uuid tag, size_t size) {
        return as_container(memory_handle_base::create_local(tag, size));
    }

     container_b open_or_create_local(uuid tag, size_t size) {
        return as_container(memory_handle_base::open_or_create_local(tag, size));
    }

namespace manifest
{
    json::object create_shm_data_manifest(string_view shm_name, size_t total_size, size_t offset) {
        return json::object{
            {path_key, shm_name},
            {kind_key, json::bj::value_from(ressource_kind::shm)},
            {offset_key, offset},
            {size_key, total_size}
        };
    }

    json::object create_file_data_manifest(string_view file_path, size_t total_size, size_t offset) {
        return json::object{
            {path_key, file_path},
            {kind_key, json::bj::value_from(ressource_kind::file)},
            {offset_key, offset},
            {size_key, total_size}
        };
    }

    json::object create_local_data_manifest(uuid tag, size_t total_size, size_t offset) {
        return json::object{
            {path_key, to_string(tag)},
            {kind_key, json::bj::value_from(ressource_kind::local)},
            {offset_key, offset},
            {size_key, total_size}
        };
    }
} // namespace manifest

    shm_issuer::shm_issuer(string name, optional<size_t> shm_size, size_t offset)
        : name(std::move(name))
        , shm_size(shm_size)
        , offset(offset)
    {}

    json::object shm_issuer::make_data_manifest(size_t byte_size) const {
        return manifest::create_shm_data_manifest(
            name,
            // If shm_size is not set, we use byte_size as the total size. Otherwise, we use the
            // maximum of shm_size and byte_size to ensure that the shm is large enough to hold the data.
            std::max(shm_size.value_or(byte_size), byte_size),
            offset
        );
    }

    string_view shm_issuer::scheme() const {
        return host::manifest_scheme;
    }

    file_issuer::file_issuer(fs::path path, optional<size_t> file_size, size_t offset)
        : path(std::move(path))
        , file_size(file_size)
        , offset(offset)
    {}

    json::object file_issuer::make_data_manifest(size_t byte_size) const {
        return manifest::create_file_data_manifest(
            path.string(),
            // If file_size is not set, we use byte_size as the total size. Otherwise, we use the
            // maximum of file_size and byte_size to ensure that the file is large enough to hold the data.
            std::max(file_size.value_or(byte_size), byte_size),
            offset
        );
    }

    string_view file_issuer::scheme() const {
        return host::manifest_scheme;
    }

    local_issuer::local_issuer(optional<size_t> size, size_t offset)
        : tag(nullopt)
        , size(size)
        , offset(offset)
    {}

    local_issuer::local_issuer(uuid tag, optional<size_t> size, size_t offset)
        : tag(tag)
        , size(size)
        , offset(offset)
    {}

    json::object local_issuer::make_data_manifest(size_t byte_size) const {
        return manifest::create_local_data_manifest(
            tag.value_or(generate_uuid()),
            // If size is not set, we use byte_size as the total size. Otherwise, we use the
            // maximum of size and byte_size to ensure that the local memory is large enough to hold the data.
            std::max(size.value_or(byte_size), byte_size),
            offset
        );
    }

    string_view local_issuer::scheme() const {
        return host::manifest_scheme;
    }

} // namespace sardine::region::host

namespace std
{
    template<>
    struct hash<sardine::region::host::ressource_identifier>
    {
        size_t operator()(const sardine::region::host::ressource_identifier& id) const noexcept {
            return std::hash<string>{}(id.name) ^ std::hash<int>{}(static_cast<int>(id.r_kind));
        }
    };
} // namespace std
