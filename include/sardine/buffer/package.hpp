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

    template<typename Ctx>
    struct package
    {
        s_package<Ctx> s_pkg;

        buffer::interface::producer<Ctx>& producer() {
            return s_pkg->producer();
        }

        buffer::interface::consumer<Ctx>& consumer() {
            return s_pkg->consumer();
        }

        const sardine::interface::mapping_descriptor& mapping() const {
            return s_pkg->mapping();
        }

        static result<package> from_manifest(Ctx& ctx, const json::object& manifest, const claim_info& info) {
            return manifest_to_buffer_package<Ctx>(ctx, manifest, info).map([](s_package<Ctx> s_pkg) {
                return package{.s_pkg = std::move(s_pkg)};
            });
        }

        static package from_manifest_or_throw(Ctx& ctx, const json::object& manifest, const claim_info& info) {
            return EMU_UNWRAP_RES_OR_THROW(from_manifest(ctx, manifest, info));
        }
    };

} // namespace buffer

} // namespace sardine