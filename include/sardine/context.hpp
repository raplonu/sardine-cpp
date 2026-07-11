#pragma once

#include <sardine/type.hpp>
#include <sardine/type/dlpack.hpp>
#include <sardine/manifest/mapper.hpp>

#include <memory>
#include <concepts>

namespace sardine
{

    struct context
    {
        virtual ~context() = default;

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

        template<typename T>
        auto from_manifest(this auto&& self, const json::value& manifest) {
            return spe::manifest_reader<T>::from_manifest(EMU_FWD(self), manifest);
        }

        template<typename T>
        auto from_manifest_or_throw(this auto&& self, const json::value& manifest) -> decltype(auto) {
            // Was using unwrap_ref here, but it does not forward correctly.
            // return unwrap_ref(EMU_UNWRAP_RES_OR_THROW(from_manifest<T>(ctx, manifest)));

            using return_type = decltype(self.template from_manifest<T>(manifest));
            if constexpr (emu::cpts::specialization_of<typename return_type::value_type, std::reference_wrapper>) {
                return EMU_UNWRAP_RES_OR_THROW(self.template from_manifest<T>(manifest)).get();
            } else {
                return EMU_UNWRAP_RES_OR_THROW(self.template from_manifest<T>(manifest));
            }
        }

    };

} // namespace sardine