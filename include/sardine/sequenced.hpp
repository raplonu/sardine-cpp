#pragma once

#include <sardine/package/sequenced.hpp>
#include <sardine/buffer/base.hpp>

namespace sardine::sequenced
{

    template<typename T>
    using box = box<T, sequenced::context>;

    // template<typename T>
    // using view_t = view_t<T, sequenced::context>;

    template<typename T>
    using producer = producer<T, sequenced::context>;

    template<typename T>
    using consumer = consumer<T, sequenced::context>;


} // namespace sardine::sequenced
