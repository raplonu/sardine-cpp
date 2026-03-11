#pragma once

#include <sardine/type/json.hpp>
#include <sardine/mapping_descriptor/type_mapper.hpp>

namespace sardine::buffer
{

    template<typename Ctx>
    result< package<Ctx> > request_from_manifest(Ctx& ctx, const json::object& manifest, const request_info& info) {
        return package<Ctx>::from_manifest(ctx, manifest, info);
    }

    struct manifest {
        json::object manifest_;
        
        template<typename T, typename Ctx>
        result<package<Ctx>> access(Ctx& ctx) const {
            constexpr auto info = make_request_info<T>();

            return request_from_manifest(ctx, manifest_, info);
        }
    };

    inline json::result< manifest > tag_invoke( const json::try_value_to_tag< manifest >&, const json::value& jv) {
        return manifest{EMU_UNWRAP( jv.try_as_object() )};
    }

} // namespace sardine::buffer
