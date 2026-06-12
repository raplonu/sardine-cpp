#pragma once

#include <sardine/type.hpp>
#include <sardine/type/dlpack.hpp>

#include <emu/dlpack.hpp>

namespace sardine
{

    struct claim_info
    {
        optional<dlpack::device_type_t> requested_dt;
    };

    template<typename T>
    constexpr claim_info make_claim_info() {
        return claim_info{ emu::dlpack::device_type_of_if_supported<T>() };
    }

} // namespace sardine