#pragma once

#include <sardine/type.hpp>
#include <sardine/error.hpp>
#include <sardine/claim_info.hpp>
#include <sardine/type/json_fwd.hpp>
#include <sardine/buffer/interface.hpp>

namespace sardine
{

namespace buffer
{

    // Note: `manifest_to_buffer_package` is declared here but not defined yet. It has to be specialized for each context.

    template<typename Ctx>
    result<s_package<Ctx>> manifest_to_buffer_package(Ctx& ctx, const json::object& manifest, const claim_info& info);

    template<typename Ctx>
    inline s_package<Ctx> manifest_to_package_or_throw(Ctx& ctx, const json::object& manifest, const claim_info& info) {
        return EMU_UNWRAP_RES_OR_THROW(manifest_to_buffer_package<Ctx>(ctx, manifest, info));
    }

} // namespace buffer

} // namespace sardine