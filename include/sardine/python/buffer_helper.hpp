#pragma once

#include <sardine/sardine.hpp>          // sardine::make_manifest
#include <sardine/sequenced.hpp>        // sequenced::{context, poly, view, producer, consumer}
#include <sardine/buffer/base.hpp>      // buffer::{view, producer, consumer}
#include <sardine/buffer/issuer.hpp>    // buffer::issuer
#include <sardine/buffer/poly.hpp>      // buffer::poly::traits
#include <sardine/concepts.hpp>         // cpts::pointer_or_reference
#include <sardine/utility.hpp>          // minimal_context_of
#include <sardine/python/cast/json.hpp> // json::value caster

#include <emu/type_traits.hpp>
#include <emu/tensor_traits.hpp>
#include <emu/concepts.hpp>
#include <emu/pybind11/cast/cstring_view.hpp>

#include <pybind11/pybind11.h>

#include <string>
#include <string_view>

namespace sardine
{

namespace detail
{

    // --- buffer_bindings<T, Traits> ---------------------------------------
    //
    // The generic implementation shared by every buffer context: it wires the
    // reader-side producer/consumer wrappers and the view maker to Python.
    // Parametrised on the value type T and the buffer Traits (poly:: / ring:: /
    // …), which pins the context type and the concrete endpoint types. The
    // public buffer_helper<T, Context> façade below selects the Traits for a
    // given context.
    //
    // producer<T>/consumer<T> are reader-side only: they cannot be constructed
    // from Python, only resolved from a manifest via __from_manifest__, exactly
    // like ctx.from_manifest<...> in producer_consumer_test.cpp. view<T> carries
    // no package -- it only synthesises the manifest those readers resolve, so
    // it exposes __make_manifest__ and nothing else.
    template<typename T, typename Traits>
    struct buffer_bindings
    {
        using traits_type   = Traits;
        using context_type  = typename Traits::context_type;
        using view_type     = buffer::view<T>;
        using producer_type = buffer::producer<T, Traits>;
        using consumer_type = buffer::consumer<T, Traits>;

        // producer/consumer report their exact context as minimal context, so the
        // __from_manifest__ binding takes context_type& directly (the concrete
        // Python context, e.g. sequenced.Context). See sardine_helper.hpp for the
        // reasoning behind binding the minimal context type.
        static_assert(std::same_as<minimal_context_of<producer_type>, context_type>);
        static_assert(std::same_as<minimal_context_of<consumer_type>, context_type>);

        static pybind11::class_<producer_type> register_producer(pybind11::module_ m, cstring_view name)
        {
            using namespace pybind11::literals;

            pybind11::class_<producer_type> cls(m, name.c_str());
            cls
                .def_static("__from_manifest__",
                    [](context_type& ctx, const json::value& manifest) -> producer_type {
                        return ctx.template from_manifest_or_throw<producer_type>(manifest);
                    }, "ctx"_a, "manifest"_a)
                .def("view", [](producer_type& self) { return self.view(); })
                .def("send", [](producer_type& self, context_type& ctx) { self.send(ctx); }, "ctx"_a)
                .def("revert", [](producer_type& self, context_type& ctx) { self.revert(ctx); }, "ctx"_a)
                // Format the view value through pybind (works for any T, including
                // numpy arrays) rather than the buffer::producer fmt formatter,
                // whose format() is non-const and so unusable with fmt v11.
                .def("__repr__", [](const producer_type& self) {
                    return "producer(" + std::string(pybind11::str(pybind11::detail::object_or_cast(self.view()))) + ")";
                })
            ;
            return cls;
        }

        static pybind11::class_<consumer_type> register_consumer(pybind11::module_ m, cstring_view name)
        {
            using namespace pybind11::literals;

            pybind11::class_<consumer_type> cls(m, name.c_str());
            cls
                .def_static("__from_manifest__",
                    [](context_type& ctx, const json::value& manifest) -> consumer_type {
                        return ctx.template from_manifest_or_throw<consumer_type>(manifest);
                    }, "ctx"_a, "manifest"_a)
                .def("view", [](consumer_type& self) { return self.view(); })
                .def("recv", [](consumer_type& self, context_type& ctx) { self.recv(ctx); }, "ctx"_a)
                .def("revert", [](consumer_type& self, context_type& ctx) { self.revert(ctx); }, "ctx"_a)
                .def("__repr__", [](const consumer_type& self) {
                    return "consumer(" + std::string(pybind11::str(pybind11::detail::object_or_cast(self.view()))) + ")";
                })
            ;
            return cls;
        }

        // view<T> is the manifest maker. The maker overload set in
        // default_manifest_maker<buffer::view<T>> depends on the shape of T, so
        // pick the matching signature at compile time. Shapes with no maker
        // overload (e.g. an opaque value type) simply get a view class without
        // __make_manifest__.
        static pybind11::class_<view_type> register_view(pybind11::module_ m, cstring_view name)
        {
            using namespace pybind11::literals;

            pybind11::class_<view_type> cls(m, name.c_str());

            if constexpr (cpts::pointer_or_reference<T>) {
                using value_type = emu::rm_ptr<emu::rm_ref<T>>;
                cls.def_static("__make_manifest__",
                    [](const buffer::issuer& issuer, size_t offset, bool is_const) {
                        return sardine::make_manifest<view_type>(issuer, offset, is_const);
                    }, "issuer"_a, "offset"_a = 0, "is_const"_a = emu::is_const<value_type>);
            }
            else if constexpr (emu::cpts::contiguous_sized_range<T>) {
                using value_type = typename emu::tensor_traits<T>::value_type;
                cls.def_static("__make_manifest__",
                    [](const buffer::issuer& issuer, size_t size, size_t offset, bool is_const) {
                        return sardine::make_manifest<view_type>(issuer, size, offset, is_const);
                    }, "issuer"_a, "size"_a, "offset"_a = 0, "is_const"_a = emu::is_const<value_type>);
            }

            return cls;
        }

        // Register the whole view/producer/consumer triad under a base name,
        // yielding "<base>View", "<base>Producer" and "<base>Consumer".
        static void register_all(pybind11::module_ m, std::string_view base_name)
        {
            const auto view_name     = std::string(base_name) + "View";
            const auto producer_name = std::string(base_name) + "Producer";
            const auto consumer_name = std::string(base_name) + "Consumer";

            register_view(m,     view_name.c_str());
            register_producer(m, producer_name.c_str());
            register_consumer(m, consumer_name.c_str());
        }
    };

} // namespace detail

    // --- buffer_helper<T, Context> ----------------------------------------
    //
    // Public façade: registers the buffer triad for value type T in an arbitrary
    // buffer context. The generic template targets any context through its
    // polymorphic (registry-resolved) traits.
    template<typename T, typename Context>
    struct buffer_helper : detail::buffer_bindings<T, buffer::poly::traits<Context>> {};

    // sequenced::context uses its canonical poly traits (sequenced::poly, which
    // is buffer::poly::traits<sequenced::context>). Spelled out as a partial
    // specialization so the sequenced spelling is the one the bindings key off.
    template<typename T>
    struct buffer_helper<T, sequenced::context> : detail::buffer_bindings<T, sequenced::poly> {};

} // namespace sardine
