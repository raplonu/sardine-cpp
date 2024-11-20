#pragma once

#include <sardine/config.hpp>
#include <sardine/region/managed/utility.hpp>
#include <sardine/sardine.hpp>

#include <boost/process/v2/pid.hpp>
#include <boost/interprocess/sync/file_lock.hpp>
#include <boost/atomic/ipc_atomic.hpp>

#include <chrono>
#include <scoped_allocator>
#include <tuple>
#include <utility>

namespace sardine
{
    constexpr auto component_info_resource_name = "sardine_comp_info";

    namespace managed = sardine::region::managed;

    using time_point = std::chrono::time_point<std::chrono::system_clock>;

    using pid_type = boost::process::v2::pid_type;

    enum class Command
    {
        pause,
        run,
        step,
        exit
    };

    enum class Status
    {
        none,
        acquired,
        running,
        pausing,
        exited,
        crashed
    };

    struct ComponentInfo
    {

        using allocator_type = managed::allocator<char>;

        managed::string f_lock_name;

        pid_type pid;
        time_point creation_time;

        boost::ipc_atomic<Command> cmd_ = Command::pause;
        boost::ipc_atomic<Status> status_ = Status::none;
        boost::ipc_atomic<size_t> loop_count = 0;

        ComponentInfo(std::string_view name, allocator_type allocator)
            : f_lock_name(name, allocator)
        {
            // Must be 6 'X', see mkstemp.
            // std::string filename = fmt::format("{}XXXXXX", prefix);
            // auto fd = mkstemp(filename.data());

        }

        // boost map is so crap, I cannot emplace ComponentInfo... So I have to move construct it.
        ComponentInfo(ComponentInfo&& other) noexcept
            : f_lock_name(std::move(other.f_lock_name))
            , pid(other.pid)
            , creation_time(other.creation_time)
        {}

        ComponentInfo(const ComponentInfo&) = delete;

        void acquire() {
            pid = boost::process::v2::current_pid();
            creation_time = std::chrono::system_clock::now();

            status_ = Status::acquired;
        }

        void release() {
            pid = pid_type{}; // Does that work ?
            status_ = Status::exited;
        }

        Command cmd() const {
            return cmd_.load();
        }

        void wait_unpause() {
            cmd_.wait(Command::pause);
        }

        void set_cmd(Command new_cmd) {
            if (cmd() != new_cmd)  {
                cmd_ = new_cmd;
                cmd_.notify_all();
            }
        }


        Status status() const {
            return status_.load();
        }

        void set_status(Status new_status) {
            if (status() != new_status) {
                status_ = new_status;
                status_.notify_all();
            }
        }
    };


    struct ComponentInfoManager
    {
        using value_type = std::pair<const managed::string, ComponentInfo>;

        using allocator_type = std::scoped_allocator_adaptor<managed::allocator<value_type>>;

        managed::map<managed::string, ComponentInfo> components;
        sardine::mutex_t mut;

        ComponentInfoManager(allocator_type allocator)
            : components(allocator)
        {}

        ComponentInfo& create_component_info(std::string_view name) {
            sardine::scoped_lock lock(mut);

            auto key = managed::string(name, components.get_allocator());

            using at = typename ComponentInfo::allocator_type;

            at alloc = components.get_allocator();

            // return components.try_emplace(
            //     std::piecewise_construct,
            //     std::forward_as_tuple(std::move(key)),
            //     std::forward_as_tuple(f_lock_name, alloc)).first->second;

            return components.emplace( std::move(key),
                ComponentInfo(name, alloc)).first->second;
        }

        void clear() {
            sardine::scoped_lock lock(mut);

            components.clear();
        }



    };

    static_assert(std::uses_allocator_v<ComponentInfo, typename ComponentInfoManager::allocator_type>);

} // namespace sardine
