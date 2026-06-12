#pragma once

#include <sardine/region/managed.hpp>
#include <sardine/region/cache.hpp>
#include <sardine/type/json_fwd.hpp>

#include <variant>

namespace sardine::memory
{

    struct pointer
    {
        std::variant<region::managed::pointer, cache::pointer> ptr;

        template<typename T, typename... Args>
        auto open_or_create(Args&&... args) & -> std::pair<region::managed::return_type<T>, region::managed_t> {
            return std::visit([&] (auto& specific_ptr) {
                return specific_ptr.template open_or_create<T>(EMU_FWD(args)...);
            }, ptr);
        }

        template<typename T, typename... Args>
        auto open_or_create(Args&&... args) && -> std::pair<region::managed::return_type<T>, region::managed_t> {
            return std::visit([&] (auto&& specific_ptr) {
                return std::move(specific_ptr).template open_or_create<T>(EMU_FWD(args)...);
            }, std::move(ptr));
        }

    };

    json::result< pointer > tag_invoke( const json::try_value_to_tag< pointer >&, const json::value& jv);

    /**
     * @brief A reference to a value living in a managed region.
     *
     * Resolved by memory::context from a manifest of the form [pointer, args...],
     * where T provides a fixed-signature factory:
     *   static std::pair<T&, region::managed_t> from_manifest(memory::pointer, Args...);
     * The context keeps the returned managed_t alive.
     */
    template<typename T>
    struct managed_request
    {
        using value_type = T;

        T& value;
    };

} // namespace sardine::managed::memory
