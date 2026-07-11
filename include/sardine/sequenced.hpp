#pragma once

#include <sardine/buffer/base.hpp>
#include <sardine/sequenced/package.hpp>
#include <sardine/sequenced/factory.hpp>

namespace sardine
{

namespace sequenced
{

    template<typename T>
    using view = view<T>;

    template<typename T>
    using producer = producer<T, sequenced::context>;

    template<typename T>
    using consumer = consumer<T, sequenced::context>;

    template<typename T>
    using box = box<T, sequenced::context>;

} // namespace sequenced

} // namespace sardine
