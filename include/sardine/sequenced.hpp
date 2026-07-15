#pragma once

#include <sardine/buffer/base.hpp>
#include <sardine/sequenced/package.hpp>
#include <sardine/sequenced/factory.hpp>

namespace sardine
{

namespace sequenced
{

namespace detail
{

    // The polymorphic traits, pinned to the sequenced context.
    using poly = sardine::detail::poly::traits<sequenced::context>;

    // The generalized wrappers, re-exported so callers can pick a concrete
    // traits bundle (e.g. detail::producer<int&, ring::traits>).
    template<typename T, typename Traits>
    using producer = sardine::detail::producer<T, Traits>;

    template<typename T, typename Traits>
    using consumer = sardine::detail::consumer<T, Traits>;

    template<typename T, typename Traits>
    using box = sardine::detail::box<T, Traits>;

} // namespace detail

    template<typename T>
    using view = sardine::view<T>;

    // Default (polymorphic) spellings: resolve the concrete scheme at runtime.
    template<typename T>
    using producer = detail::producer<T, detail::poly>;

    template<typename T>
    using consumer = detail::consumer<T, detail::poly>;

    template<typename T>
    using box = detail::box<T, detail::poly>;

} // namespace sequenced

} // namespace sardine
