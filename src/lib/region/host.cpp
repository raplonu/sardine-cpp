#include <sardine/region/host.hpp>
#include <sardine/region/host/utility.hpp>
#include <sardine/error.hpp>
#include <sardine/memory_converter.hpp>
#include <sardine/type/json.hpp>

#include <emu/pointer.hpp>
#include <emu/string.hpp>
#include <emu/managed_object.hpp>

#include <boost/interprocess/detail/os_thread_functions.hpp>

namespace sardine::region::host
{

    struct memory_handle : emu::managed_object<string, memory_handle>
    {
        using base_t = emu::managed_object<string, memory_handle>;
        using base_t::s_value_type;
        friend base_t;

    protected:
        memory_handle(m_region region, ressource_kind r_kind)
            : region_(std::move(region)), r_kind(r_kind)
        {}

        m_region region_;
        ressource_kind r_kind;

    public:
        m_region& region() { return region_; }
        ressource_kind kind() const { return r_kind; }

        span_b bytes() {
            return {static_cast<byte*>(region_.get_address()), region_.get_size()};
        }

        static auto open_shm(string name, bool /* read_only */) -> s_value_type {
            return try_emplace_invoke(name, [s = name.c_str()] {
                auto res = boost::interprocess::shared_memory_object(boost::interprocess::open_only, s, boost::interprocess::read_write);
                return new memory_handle(m_region(res, boost::interprocess::read_write), ressource_kind::shm);
            }).first;
        }

        static auto create_shm(string name, size_t size, bool /* read_only */) -> s_value_type {
            return try_emplace_invoke(name, [s = name.c_str(), size] {
                auto res = boost::interprocess::shared_memory_object(boost::interprocess::create_only, s, boost::interprocess::read_write);
                res.truncate(size);
                return new memory_handle(m_region(res, boost::interprocess::read_write), ressource_kind::shm);
            }).first;
        }

        static auto open_or_create_shm(string name, size_t size, bool /* read_only */) -> s_value_type {
            return try_emplace_invoke(name, [s = name.c_str(), size] {
                auto res = boost::interprocess::shared_memory_object(boost::interprocess::open_or_create, s, boost::interprocess::read_write);
                res.truncate(size);
                return new memory_handle(m_region(res, boost::interprocess::read_write), ressource_kind::shm);
            }).first;
        }

        static auto open_file(string path, bool /* read_only */) -> s_value_type {
            return try_emplace_invoke(path, [p = path.c_str()] {
                auto res = boost::interprocess::file_mapping(p, boost::interprocess::read_write);
                return new memory_handle(m_region(res, boost::interprocess::read_write), ressource_kind::file);
            }).first;
        }

        static auto create_file(string path, size_t size, bool /* read_only */) -> s_value_type {
            return try_emplace_invoke(path, [p = path.c_str(), size] {
                {  //Create a file
                    std::filebuf fbuf;
                    fbuf.open(p, std::ios_base::in | std::ios_base::out
                                        | std::ios_base::trunc | std::ios_base::binary);
                    //Set the size
                    fbuf.pubseekoff(size - 1, std::ios_base::beg);
                }
                auto res = boost::interprocess::file_mapping(p, boost::interprocess::read_write);
                return new memory_handle(m_region(res, boost::interprocess::read_write), ressource_kind::file);
            }).first;
        }

        static auto open_or_create_file(string path, size_t size, bool /* read_only */) -> s_value_type {
            return try_emplace_invoke(path, [p = path.c_str(), size] {
                {  //Create a file
                    std::filebuf fbuf;
                    fbuf.open(p, std::ios_base::in | std::ios_base::out
                                        | std::ios_base::trunc | std::ios_base::binary);
                    //Set the size
                    fbuf.pubseekoff(size - 1, std::ios_base::beg);
                    fbuf.sputc(0);
                }
                auto res = boost::interprocess::file_mapping(p, boost::interprocess::read_write);
                return new memory_handle(m_region(res, boost::interprocess::read_write), ressource_kind::file);
            }).first;
        }
    };

namespace
{

    auto as_container(typename memory_handle::s_value_type&& memory_handle) -> container_b {
        auto bytes = memory_handle->bytes();
        return container_b(bytes, emu::capsule(std::move(memory_handle)));
    }

} // namespace


    container_b open_shm(string name, bool /* read_only */) {
        auto s_handle = memory_handle::open_shm(std::move(name), false);
        return as_container(std::move(s_handle));
    }

    container_b create_shm(string name, size_t file_size, bool /* read_only */) {
        auto s_handle = memory_handle::create_shm(std::move(name), file_size, false);
        return as_container(std::move(s_handle));
    }

    container_b open_or_create_shm(string name, size_t file_size, bool /* read_only */) {
        auto s_handle = memory_handle::open_or_create_shm(std::move(name), file_size, false);
        return as_container(std::move(s_handle));
    }

    container_b open_file(fs::path path, bool /* read_only */) {
        auto s_handle = memory_handle::open_file(fs::absolute(std::move(path)).string(), false);
        return as_container(std::move(s_handle));
    }

    container_b create_file(fs::path path, size_t file_size, bool /* read_only */) {
        auto s_handle = memory_handle::create_file(fs::absolute(std::move(path)).string(), file_size, false);
        return as_container(std::move(s_handle));
    }

    container_b open_or_create_file(fs::path path, size_t file_size, bool /* read_only */) {
        auto s_handle = memory_handle::open_or_create_file(fs::absolute(std::move(path)).string(), file_size, false);
        return as_container(std::move(s_handle));
    }


} // namespace sardine::region::host
