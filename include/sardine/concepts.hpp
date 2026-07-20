#pragma once

#include <sardine/fwd.hpp>

#include <emu/concepts.hpp>
#include <emu/span.hpp>
#include <emu/mdspan.hpp>

namespace sardine::cpts
{

    // Enforces that contexts derive from context so converters can query device ids
    // uniformly through the base interface.
    template<typename Ctx>
    concept context = std::derived_from<Ctx, sardine::context>;

    template<typename T>
    concept pointer_or_reference = emu::cpts::pointer<T> or emu::cpts::ref<T>;

    //TODO: find better name
    template<typename T>
    concept tensor_based = pointer_or_reference<T> or emu::cpts::contiguous_sized_range<T> or emu::cpts::mdspan<T>;

    template<typename T>
    concept has_make_manifest = requires {
        &T::make_manifest;
    };

    template<typename T>
    concept has_from_manifest = requires {
        &T::from_manifest;
    };

    // Alias: a type is "manifest aware" if it can be built from a manifest.
    template<typename T>
    concept manifest_aware = has_from_manifest<T>;

    template<typename T>
    concept not_manifest_aware = not manifest_aware<T>;

} // namespace sardine::cpts
