#pragma once

#include <pybind11/pytypes.h>
#include <sardine/concepts.hpp>
#include <sardine/context.hpp>
#include <sardine/mapping_descriptor/type_mapper.hpp>
#include <sardine/python/cast/json.hpp>

#include <emu/type_name.hpp>
#include <emu/utility.hpp>

#include <pybind11/pybind11.h>
#include <type_traits>

PYBIND11_NAMESPACE_BEGIN(PYBIND11_NAMESPACE)
PYBIND11_NAMESPACE_BEGIN(detail)

// stupid "py::detail::is_move_constructible" that check if value_type is move constructible.
template<typename T>
struct is_move_constructible<sardine::type_mapper<T>> : std::true_type {};

PYBIND11_NAMESPACE_END(detail)
PYBIND11_NAMESPACE_END(PYBIND11_NAMESPACE)


namespace sardine
{

    //TODO: change default policy to automatic.
    template<typename RequestedType = emu::use_default, typename T>
    void sardine_register(pybind11::class_<T> cls) {
        namespace py = pybind11;

        using requested_type = emu::not_default_or<RequestedType, T>;

        using mapper_t = sardine::type_mapper<requested_type>;

        // Only types that opt in (via a static T::make_manifest) get the method;
        // sardine.make_manifest() in Python falls back to TypeError otherwise.
        if constexpr (cpts::has_make_manifest<T>) {
            cls.def_static("__make_manifest__", &T::make_manifest);
        }

        // Mirrors __make_manifest__ above, but for reading. Bind the context
        // parameter to T's minimal_context_type — the least-derived context
        // able to resolve T, computed recursively from its from_manifest
        // arguments (see manifest_reader / from_manifest_minimal_context_t).
        // ctx.from_manifest<T> uses C++23 deducing-this, so the context's
        // *static* type at the call site drives dispatch (no virtual dispatch).
        // Binding minimal_context_type& means a more-derived Python context
        // (e.g. sequenced.Context for a T needing only sardine::context) still
        // binds via a safe upcast, while a T that genuinely needs a derived
        // context correctly rejects a base one.
        if constexpr (cpts::has_from_manifest<T>) {
            using ctx_t = minimal_context_of<T>;
            cls.def_static("__from_manifest__", [](ctx_t& ctx, const json::value& manifest) -> T {
                return ctx.template from_manifest_or_throw<T>(manifest);
            });
        }

        // if constexpr (not cpts::url_of_aware< emu::rm_cvref<T> > or not cpts::from_url_aware< emu::rm_cvref<T> >) {
        //     py::class_<mapper_t>(cls, "SardineMapper")
        //     .def_static("check", [](const interface::mapping& mapping, const url_view& url) -> void {
        //         EMU_CHECK_ERRC_OR_THROW_LOG(mapper_t::check(mapping), "mapping check failed");
        //     })
        //     .def(py::init(&mapper_t::from_mapping))
        //     .def(py::init(&mapper_t::from))
        //     .def_property_readonly("mapping", &mapper_t::mapping)
        //     .def("from_memoryview", [](mapper_t& mapper, py::memoryview mv) -> T& {
        //         Py_buffer* buffer = PyMemoryView_GET_BUFFER(mv.ptr());

        //         if (buffer == nullptr)
        //             throw std::runtime_error("memoryview is not valid");

        //         container_b container = {static_cast<byte*>(buffer->buf), static_cast<size_t>(buffer->len)}; // , emu::capsule(std::move(mv))

        //         return mapper.convert(std::move(container));
        //     }, py::return_value_policy::reference, py::keep_alive<0, 2>()) // As long as the returned object is alive, the memoryview is kept alive.
        //     .def_property_readonly_static("requested_device_type", [](py::object /* self */) -> device_type_t {
        //         return emu::location_type_of<requested_type>::device_type;
        //     })
        //     .def_static("as_memoryview", [](const T& value) -> py::memoryview {
        //         //TODO: no, we don't want to necessary take the whole object in memory.
        //         auto bytes = mapper_t::as_bytes(value);

        //         return py::memoryview::from_memory( emu::v_ptr_of(bytes), bytes.size());
        //     })
        //     .def("url_of", [](const T& value) -> url {
        //         return sardine::url_of_or_throw(value);
        //     })
        //     .def_property_readonly_static("type", [cls](py::object /* self */) -> py::object {
        //         return cls;
        //     });
        // }
    }

} // namespace sardine
