#pragma once

#include <sardine/logger.hpp>
#include <sardine/type.hpp>
#include <sardine/error.hpp>
#include <sardine/memory/interface.hpp>
#include <sardine/type/json_fwd.hpp>
#include <sardine/claim_info.hpp>
#include <sardine/mapping_descriptor/type_mapper.hpp>

#include <functional>

namespace sardine::memory
{



    using package_factory = std::function<result<s_package>(const json::object&)>;

    void register_memory_package_factory(string&& scheme_name, package_factory&& creator);

    result<s_package> manifest_to_memory_package(const json::object& manifest, const claim_info& info);

    inline s_package manifest_to_memory_package_or_throw(const json::object& manifest, const claim_info& info) {
        return EMU_UNWRAP_RES_OR_THROW(manifest_to_memory_package(manifest, info));
    }

    struct package
    {
        s_package s_pkg;

        span_b bytes() {
            return s_pkg->bytes();
        }

        span_b region() {
            return s_pkg->region();
        }

        dlpack::device_t device() const {
            return s_pkg->device();
        }

        static result<package> from_manifest(const json::object& manifest, const claim_info& info) {
            return manifest_to_memory_package(manifest, info).map([](s_package s_pkg) {
                return package{.s_pkg = std::move(s_pkg)};
            });
        }

        static package from_manifest_or_throw(const json::object& manifest, const claim_info& info) {
            return EMU_UNWRAP_RES_OR_THROW(from_manifest(manifest, info));
        }
    };

    struct context_base
    {
        // Moving the bag to heap in order to reduce the size of context.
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
    };

} // namespace sardine::memory

#define SARDINE_REGISTER_MEMORY_PACKAGE_FACTORY(NAME, SCHEME, FACTORY)   \
extern "C" __attribute__ ((constructor)) void NAME() {                   \
    EMU_DEBUG_LOGGER("Registering memory factory: {}", SCHEME);          \
    ::sardine::memory::register_memory_package_factory(SCHEME, FACTORY); \
}
