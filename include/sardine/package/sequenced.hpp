#pragma once

#include <sardine/type.hpp>
#include <sardine/type/json.hpp>
#include <sardine/buffer/interface.hpp>
#include <sardine/package/interface.hpp>

#include <functional>

namespace sardine::sequenced
{

    /**
     * @brief The default context for the host.
     *
     */
    struct context {

    };

namespace interface
{

    using package = buffer::interface::package<sequenced::context>;

    using producer = buffer::interface::producer<sequenced::context>;
    using consumer = buffer::interface::consumer<sequenced::context>;

} // namespace interface

    using s_package = buffer::s_package<sequenced::context>;

    using package_factory = std::function<result<s_package>(const json::object&, const request_info& info)>;

    void register_package_factory(string&& scheme_name, package_factory&& creator);

} // namespace sardine::sequenced

/// In debug mode, this macro will print a message to the console when the factory is registered.
/// Hopefully, this will happen when the shared library is loaded.

/// Note: extern "C" is used to prevent name mangling. thus, it is then possible when compiling a static library
/// to force the linker to keep the symbols using the "-Wl,-u,NAME" flag with NAME being the name of the constructor.

#define SARDINE_REGISTER_SEQUENCED_PACKAGE_FACTORY(NAME, SCHEME, CREATOR)                        \
    extern "C" __attribute__ ((constructor)) void NAME() {                                    \
        EMU_DEBUG_LOGGER("Registering buffer factory: {}", SCHEME); \
        ::sardine::sequenced::register_package_factory(SCHEME, CREATOR); \
    }
