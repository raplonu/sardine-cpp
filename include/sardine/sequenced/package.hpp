#pragma once

#include <sardine/logger.hpp>
#include <sardine/type.hpp>
#include <sardine/buffer/interface.hpp>
#include <sardine/claim_info.hpp>
#include <sardine/buffer/poly.hpp>
#include <sardine/context.hpp>

#include <functional>

namespace sardine::sequenced
{

    /**
     * @brief The default context for the host.
     *
     */
    struct context : sardine::context
    {

    };

    // The polymorphic traits, pinned to the sequenced context.
    using poly = buffer::poly::traits<sequenced::context>;

namespace interface
{
    using producer = buffer::interface::producer<sequenced::context>;
    using consumer = buffer::interface::consumer<sequenced::context>;

} // namespace interface

    using s_package = buffer::s_package<sequenced::context>;

    using package_factory = std::function<result<s_package>(sequenced::context& ctx, const json::object&, const claim_info& info)>;

    void register_package_factory(string&& scheme_name, package_factory&& creator);

} // namespace sardine::sequenced

/// In debug mode, this macro will print a message to the console when the factory is registered.
/// Hopefully, this will happen when the shared library is loaded.

/// Note: extern "C" is used to prevent name mangling. thus, it is then possible when compiling a static library
/// to force the linker to keep the symbols using the "-Wl,-u,NAME" flag with NAME being the name of the constructor.

/// CREATOR builds a *concrete* package (result<ActualPackage>); the macro adapts
/// it into an interface_package so the registry can store it behind the interface.
#define SARDINE_REGISTER_SEQUENCED_PACKAGE_FACTORY(NAME, SCHEME, CREATOR)                                 \
    extern "C" __attribute__ ((constructor)) void NAME() {                                                \
        EMU_DEBUG_LOGGER("Registering sequenced factory: {}", SCHEME);                                    \
        ::sardine::sequenced::register_package_factory(SCHEME,                                            \
            [](::sardine::sequenced::context& ctx, const ::sardine::json::object& manifest,               \
               const ::sardine::claim_info& info) -> ::sardine::result<::sardine::sequenced::s_package> { \
                return CREATOR(ctx, manifest, info).map([](auto pkg) -> ::sardine::sequenced::s_package { \
                    return ::sardine::buffer::detail::make_shared_package(std::move(pkg));                \
                });                                                                                       \
            });                                                                                           \
    }
