#pragma once

#include <sardine/type.hpp>

#include <memory>

namespace sardine::buffer
{

namespace interface
{

    struct view_t
    {
        virtual ~view_t() = default;

        virtual span_b bytes() = 0;
    };


    template <typename Ctx>
    struct producer : view_t
    {
        virtual ~producer() = default;

        virtual void   send(Ctx&) = 0;
        virtual void   revert(Ctx&) = 0;
    };

    template <typename Ctx>
    struct consumer : view_t
    {
        virtual ~consumer() = default;

        virtual void   recv(Ctx&) = 0;
        virtual void   revert(Ctx&) = 0;
    };

} // namespace interface

} // namespace sardine::buffer
