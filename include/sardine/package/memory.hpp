#pragma once

#include <sardine/type.hpp>
#include <sardine/logger.hpp>
#include <sardine/package/interface.hpp>
#include <sardine/type/json_fwd.hpp>
#include <sardine/type/dlpack.hpp>

#include <memory>
#include <functional>

namespace sardine::memory
{

namespace interface
{

    struct package
    {
        virtual span_b bytes() = 0;

        virtual span_b region() {
            return bytes();
        }

        virtual dlpack::device_t device() const = 0;
    };

} // namespace interface

    using s_package = std::shared_ptr< interface::package >;

    using package_factory = std::function<result<s_package>(const json::object&)>;

    void register_memory_package_factory(string&& scheme_name, package_factory&& creator);


    result<s_package> manifest_to_memory_package(const json::object& manifest, const request_info& info);

    inline s_package manifest_to_memory_package_or_throw(const json::object& manifest, const request_info& info) {
        return EMU_UNWRAP_RES_OR_THROW(manifest_to_memory_package(manifest, info));
    }

} // namespace sardine::memory

#define SARDINE_REGISTER_MEMORY_PACKAGE_FACTORY(NAME, SCHEME, FACTORY)       \
    extern "C" __attribute__ ((constructor)) void NAME() {                   \
        EMU_DEBUG_LOGGER("Registering memory factory: {}", SCHEME);          \
        ::sardine::memory::register_memory_package_factory(SCHEME, FACTORY); \
    }
