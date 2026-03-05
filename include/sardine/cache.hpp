#pragma once

#include <sardine/type.hpp>
#include <sardine/region/managed.hpp>

#include <tuple>

namespace sardine::cache
{

namespace detail
{

    region::managed_t get_managed_cache(size_t required_space);

    inline constexpr size_t default_cache_size = 1024;
    inline constexpr size_t max_attempts = 5;

} // namespace detail

    template<typename T, typename... Args>
    auto request(Args&&... args) -> decltype(auto) {
        size_t required_space = detail::default_cache_size;
        for(size_t attempt = 0; attempt < detail::max_attempts; ++attempt) {
            try{
                // No need to check. anonymous will always be created.
                return detail::get_managed_cache(required_space).create_unchecked<T>(region::managed::anonymous_instance, args...);
            } catch (const region::managed::bad_alloc& e) {
                EMU_DEBUG_LOGGER("Cache allocation failed with size {} bytes, error: {}. Retrying with larger cache.\n", required_space, e.what());
                required_space *= 2;
            }
        }
        EMU_THROW_WHAT(sardine::errc::cache_max_attempts_exceeded, "Failed to allocate instanciate {} in cache.", emu::type_name<T>);
    }

    template<typename T, typename... Args>
    auto request_with_manifest(Args&&... args) {
        size_t required_space = detail::default_cache_size;
        for(size_t attempt = 0; attempt < detail::max_attempts; ++attempt) {
            try{
                // No need to check. anonymous will always be created.
                auto cache = detail::get_managed_cache(required_space);
                decltype(auto) value = cache.create_unchecked<T>(region::managed::anonymous_instance, args...);
                auto manifest = cache.manifest_of(value);
                return std::pair<decltype(value), json::object>(EMU_FWD(value), std::move(manifest));
            } catch (const region::managed::bad_alloc& e) {
                EMU_DEBUG_LOGGER("Cache allocation failed with size {} bytes, error: {}. Retrying with larger cache.\n", required_space, e.what());
                required_space *= 2;
            }
        }
        EMU_THROW_WHAT(sardine::errc::cache_max_attempts_exceeded, "Failed to allocate instanciate {} in cache.", emu::type_name<T>);
    }

    void clear();

} // namespace sardine::cache
