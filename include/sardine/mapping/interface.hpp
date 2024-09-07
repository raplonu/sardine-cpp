#pragma once

#include <sardine/type.hpp>

namespace sardine::interface
{

    struct mapping_descriptor
    {
        virtual ~mapping_descriptor() = default;

        virtual size_t item_size() const = 0;
        virtual size_t offset() const = 0;
        virtual std::span<const size_t> extents() const = 0;
        virtual bool is_strided() const { return false; }
        virtual std::span<const size_t> strides() const { return {}; }
    };

} // namespace sardine::interface
