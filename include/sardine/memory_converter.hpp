#pragma once

#include <sardine/type.hpp>
#include <emu/detail/dlpack_types.hpp>

#include <functional>

namespace sardine
{
    using converter_t = std::function<optional<result<span_b>>(bytes_and_device, emu::dlpack::device_type_t)>;

    void register_converter( converter_t converter );

    result<span_b> convert_bytes( bytes_and_device result, emu::dlpack::device_type_t requested_device_type );

} // namespace sardine

#define SARDINE_REGISTER_DEVICE_FINDER                                         \
    static ::sardine::converter_t EMU_CONCAT(device_finder_, __LINE__)();             \
    void __attribute__ ((constructor)) EMU_UNIQUE_NAME(init_device_finder)() { \
        ::sardine::register_converter(EMU_CONCAT(device_finder_, __LINE__)()); \
    }                                                                          \
    static ::sardine::converter_t EMU_CONCAT(device_finder_, __LINE__)()
