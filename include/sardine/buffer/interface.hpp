#pragma once

#include <sardine/type.hpp>
#include <sardine/mapping_descriptor/interface.hpp>

#include <memory>

namespace sardine::buffer
{

namespace interface
{

    struct view
    {
        virtual ~view() = default;

        virtual span_b bytes() = 0;
    };

    template <typename Ctx>
    struct producer : view
    {
        virtual ~producer() = default;

        virtual void   send(Ctx&) = 0;
        virtual void   revert(Ctx&) = 0;
    };

    template <typename Ctx>
    struct consumer : view
    {
        virtual ~consumer() = default;

        virtual void   recv(Ctx&) = 0;
        virtual void   revert(Ctx&) = 0;
    };

    template<typename Ctx>
    struct package
    {

        virtual ~package() = default;

        virtual buffer::interface::producer<Ctx>& producer() = 0;
        virtual buffer::interface::consumer<Ctx>& consumer() = 0;

        virtual const sardine::interface::mapping_descriptor& mapping() const = 0;
    };
    
} // namespace interface

    template<typename Ctx>
    using s_package = std::shared_ptr< interface::package<Ctx> >;

} // namespace sardine::buffer
