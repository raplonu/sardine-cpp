#pragma once

#include <sardine/type.hpp>
#include <sardine/type/dlpack.hpp>

#include <memory>

namespace sardine::memory
{

namespace interface
{

    struct package
    {
        virtual ~package() = default;

        virtual span_b bytes() = 0;

        virtual span_b region() {
            return bytes();
        }

        virtual dlpack::device_t device() const = 0;
    };

} // namespace interface

    using s_package = std::shared_ptr< interface::package >;

} // namespace sardine::memory
