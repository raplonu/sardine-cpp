#pragma once

#include <sardine/type/json.hpp>
#include <sardine/context_base.hpp>
#include <sardine/mapping_descriptor/type_mapper.hpp>

namespace sardine::buffer
{

    // template<typename Ctx>
    // result< package<Ctx> > claim_from_manifest(Ctx& ctx, const json::object& manifest, const claim_info& info) {
    //     return package<Ctx>::from_manifest(ctx, manifest, info);
    // }

    // struct manifest {
    //     json::object manifest_;

    //     template<typename T, cpts::context Ctx>
    //     result<package<Ctx>> access(Ctx& ctx) const {
    //         const auto info = make_claim_info<T>(ctx);

    //         return claim_from_manifest(ctx, manifest_, info);
    //     }
    // };

    template<typename T, cpts::context Ctx>
    result<package<Ctx>> access(json::object manifest, Ctx& ctx) {
        const auto info = make_claim_info<T>(ctx);

        return package<Ctx>::from_manifest(ctx, manifest, info);
    }

    // inline json::result< manifest > tag_invoke( const json::try_value_to_tag< manifest >&, const json::value& jv) {
    //     return manifest{EMU_UNWRAP( jv.try_as_object() )};
    // }

} // namespace sardine::buffer
