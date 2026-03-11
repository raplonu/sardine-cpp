#pragma once

#include <sardine/type.hpp>
#include <sardine/type/dlpack.hpp>

#include <emu/dlpack.hpp>

namespace sardine
{

    struct request_info
    {
        optional<dlpack::device_type_t> requested_dt;
    };

    template<typename T>
    constexpr request_info make_request_info() {
        return request_info{ emu::dlpack::device_type_of_if_supported<T>() };
    }

} // namespace sardine