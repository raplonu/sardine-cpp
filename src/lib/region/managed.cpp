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

        ~memory_handle() = default;

        static auto open(std::string name) -> s_value_type {
            const auto* c_name = name.c_str();
            return try_emplace_invoke(std::move(name), [c_name] {
                return new shared_memory(bi::open_only, c_name);
            }).first;
        }

        static auto create(std::string name, size_t size) -> s_value_type {
            const auto* c_name = name.c_str();
            return try_emplace_invoke(std::move(name), [c_name, size] {
                return new shared_memory(bi::create_only, c_name, size);
            }).first;
        }

        static auto open_or_create(std::string name, size_t size) -> s_value_type {
            const auto* c_name = name.c_str();
            return try_emplace_invoke(std::move(name), [c_name, size] {
                return new shared_memory(bi::open_or_create, c_name, size);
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

} // namespace managed

} // namespace sardine::region
