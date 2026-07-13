#pragma once

#include <sardine/memory/interface.hpp>
#include <sardine/memory/package.hpp>
#include <sardine/type/json.hpp>
#include <sardine/mapping_descriptor/interface.hpp>
#include <sardine/mapping_descriptor/type_mapper.hpp>

#include <tuple>

namespace sardine::memory
{

    struct issuer
    {
        virtual ~issuer() = default;

        virtual string_view scheme() const = 0;

        virtual json::object make_data_manifest(size_t byte_size) const = 0;

        virtual json::object make_manifest(const sardine::interface::mapping_descriptor& mapping) const;

        // Same as above but with an explicit backing-region size (in bytes),
        // used when the region must be larger than the mapping's own span — e.g.
        // a sub-view whose parent allocation is bigger than the view itself.
        json::object make_manifest(const sardine::interface::mapping_descriptor& mapping, size_t data_byte_size) const;

    };

    // // A non-owning view into memory that was claimed from a manifest.
    // // The context keeps the backing package alive via keep_alive; this struct holds no pkg.
    // template<typename T>
    // struct request
    // {
    //     using access_type = access_type_of<T>;

    //     access_type value;
    // };

    // // An owning handle to memory claimed from a manifest.
    // // pkg keeps the backing memory alive; value is a typed view into pkg.bytes().
    // // Prefer request<T> when ownership should live in the context instead of the caller.
    // template<typename T>
    // struct claim
    // {
    //     using access_type = access_type_of<T>;

    //     access_type value;

    //     package pkg;

    // };

    // // Resolves a single manifest entry into a typed view of its memory.
    // // ctx supplies the device id used by converters when the package's native device
    // // differs from the device type implied by T.
    // template<typename T>
    // result< claim<T> > claim_from_manifest(const json::value& jv, const context& ctx) {
    //     const auto manifest = EMU_UNWRAP(json::try_value_to<json::object>(jv));

    //     using type = T;

    //     const auto info = make_claim_info<type>(ctx);

    //     auto pkg = EMU_UNWRAP( package::from_manifest(manifest, info) );
    //     auto mapping = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO(manifest, mapping_key, default_mapping_descriptor);

    //     auto mapper = EMU_UNWRAP(sardine::mapper_from_mapping< type >(mapping));

    //     return claim<T>{
    //         .value = std::move(mapper).convert(pkg.bytes()),
    //         .pkg = std::move(pkg)
    //     };
    // }

} // namespace sardine::memory
