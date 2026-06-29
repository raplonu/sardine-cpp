#pragma once

#include <sardine/type.hpp>
#include <sardine/error.hpp>
#include <sardine/memory/interface.hpp>
#include <sardine/claim_info.hpp>

#include <functional>

namespace sardine
{

namespace registry
{
    // A converter reframes a package for a different device type without copying data.
    // Returns nullopt to decline (not this converter's job); returns an error result
    // if the conversion was attempted but failed.
    using converter_t = std::function<optional<result<memory::s_package>>(memory::s_package, const claim_info&)>;

    void register_converter( converter_t converter);

} // namespace registry

    // Passthrough if native device == requested device (or requested is nullopt).
    // Otherwise tries each registered converter in order; returns
    // location_conversion_not_handle if none accepts the combination.
    result<memory::s_package> convert_bytes( memory::s_package input, const claim_info& info );

} // namespace sardine

// Register a converter that will be tried by convert_bytes for every claim.
// Link the translation unit that calls this macro to activate the converter.
#define SARDINE_REGISTER_MEMORY_CONVERTER(NAME, CONVERTER)     \
    extern "C" __attribute__ ((constructor)) void NAME() {                    \
        EMU_DEBUG_LOGGER("Registering memory converter: " #NAME "\n");           \
        ::sardine::registry::register_converter(CONVERTER); \
    }
