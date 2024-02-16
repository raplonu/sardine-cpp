#pragma once

#include <sardine/shared_memory/utility.hpp>
#include <sardine/shared_memory/manager.hpp>

#include <boost/interprocess/shared_memory_object.hpp>

namespace sardine
{

namespace managed::spe
{

    template<typename T>
    struct managed_adaptor;

} // namespace managed::spe

    struct shared_memory_t {

    };


namespace spe
{

    template<typename T>
    struct default_shared_memory
    {
        template<typename... Args>
        static auto create(mapped_region region, Args&&... args) -> decltype(auto) {
            return *new (region.get_address()) T(std::forward<Args>(args)...);
        }

        static auto open(mapped_region region) -> decltype(auto) {
            return *reinterpret_cast<T*>(region.get_address());
        }

        static auto destroy(mapped_region region) -> decltype(auto) {
            return reinterpret_cast<T*>(region.get_address())->~T();
        }

        static auto from_address(mapped_region region, std::byte* address) -> decltype(auto) {
            return *reinterpret_cast<T*>(address);
        }

        static auto address_of(const T& value) -> const std::byte* {
            return reinterpret_cast<const std::byte*>(&value);
        }


    };


    template<typename T>
    struct shared_memory_adaptor : default_managed_adaptor<T>
    {};

} // namespace spe

    shared_memory_t open(std::string name);

    shared_memory_t create(std::string name, std::size_t file_size);

    shared_memory_t open_or_create(std::string name, std::size_t file_size);

} // namespace sardine
