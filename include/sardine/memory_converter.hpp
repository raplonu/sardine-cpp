#pragma once

#include <sardine/type.hpp>
#include <sardine/error.hpp>
#include <sardine/memory/interface.hpp>
#include <sardine/request_info.hpp>

#include <functional>

namespace sardine
{

namespace registry
{
    using converter_t = std::function<optional<result<memory::s_package>>(memory::s_package, const request_info&)>;

    void register_converter( converter_t converter);

} // namespace registry

    result<memory::s_package> convert_bytes( memory::s_package input, const request_info& info );

} // namespace sardine

#define SARDINE_REGISTER_MEMORY_CONVERTER(NAME, CONVERTER)     \
    extern "C" __attribute__ ((constructor)) void NAME() {                    \
        EMU_DEBUG_LOGGER("Registering memory converter: " #NAME "\n");           \
        ::sardine::registry::register_converter(CONVERTER); \
    }
