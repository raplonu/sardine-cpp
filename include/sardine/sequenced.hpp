#pragma once

#include <sardine/buffer/base.hpp>
#include <sardine/sequenced/package.hpp>

namespace sardine::sequenced
{

    template<typename T>
    using view = buffer::view<T>;

    // Default (polymorphic) spellings: resolve the concrete scheme at runtime.
    template<typename T>
    using producer = buffer::producer<T, poly>;

    template<typename T>
    using consumer = buffer::consumer<T, poly>;

    template<typename T>
    using box = buffer::box<T, poly>;

} // namespace sardine::sequenced
