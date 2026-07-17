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

        virtual span_b bytes() const = 0;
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

namespace detail
{



} // namespace detail

    // Adapts any concrete package (one exposing concrete producer()/consumer()/
    // mapping() and a context_type) to the polymorphic interface::package. The
    // concrete producer/consumer implicitly upcast to the interface refs. This
    // lets a scheme build a single concrete package that the registry stores
    // behind the interface, while a concrete reader can recover `actual`.
    template<typename ActualPackage>
    struct interface_package : interface::package<typename ActualPackage::context_type>
    {
        using context_type = typename ActualPackage::context_type;

        ActualPackage actual;

        interface_package(ActualPackage actual)
            : actual(std::move(actual))
        {}

        interface::producer<context_type>& producer() override { return actual.producer(); }
        interface::consumer<context_type>& consumer() override { return actual.consumer(); }

        const sardine::interface::mapping_descriptor& mapping() const override { return actual.mapping(); }
    };

    template<typename Ctx>
    using s_package = std::shared_ptr< interface::package<Ctx> >;

} // namespace sardine::buffer
