#pragma once

#include <sardine/type.hpp>
#include <sardine/type/dlpack.hpp>

#include <memory>
#include <concepts>

namespace sardine
{

    struct context_base
    {
        virtual ~context_base() = default;

        // On heap so that concrete context subclasses remain small on the stack.
        std::unique_ptr<bag> package_bag;

        bag& get_package_bag() {
            if (!package_bag) {
                package_bag = std::make_unique<bag>();
            }
            return *package_bag;
        }

        void keep_alive(auto pkg) {
            get_package_bag().add(capsule(std::move(pkg)));
        }

        // Returns the device id this context owns for the given device type, or nullopt if
        // it has no opinion. nullopt is not an error — converters treat it as "current
        // device" (e.g. cudaGetDevice()), never as "device 0". A host context always
        // returns nullopt and that is correct host behaviour.
        virtual optional<int32_t> get_device_id(dlpack::device_type_t dt) const {
            return nullopt;
        }

    };

namespace cpts
{

    // Enforces that contexts derive from context_base so converters can query device ids
    // uniformly through the base interface.
    template<typename Ctx>
    concept context = std::derived_from<Ctx, context_base>;

} // namespace cpts

} // namespace sardine