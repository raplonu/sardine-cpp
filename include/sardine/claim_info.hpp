#pragma once

#include <sardine/type.hpp>
#include <sardine/type/dlpack.hpp>
#include <sardine/context_base.hpp>

#include <emu/dlpack.hpp>

namespace sardine
{

    // Carries context through the claim pipeline (claim_from_manifest →
    // manifest_to_memory_package → convert_bytes → converters) without requiring any
    // of those inner functions to add a ctx parameter.
    // Never store a claim_info: the ctx reference dangles once the from_manifest call returns.
    struct claim_info
    {
        optional<dlpack::device_type_t> requested_dt; // nullopt = device-agnostic type
        const context_base& ctx; // non-owning; the caller's context outlives this struct
    };

    // Deduces requested_dt from T at compile time; ctx must be supplied explicitly.
    template<typename T>
    claim_info make_claim_info(const context_base& ctx) {
        return claim_info{ emu::dlpack::device_type_of_if_supported<T>(), ctx };
    }

} // namespace sardine