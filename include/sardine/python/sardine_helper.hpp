#pragma once

#include <sardine/url.hpp>
#include <sardine/python/cast/url.hpp>

#include <emu/type_name.hpp>

#include <pybind11/pybind11.h>

namespace sardine
{

    //TODO: change default policy to automatic.
    template<typename RequestedType = emu::use_default, typename T>
    void sardine_register(pybind11::class_<T> cls) {
        namespace py = pybind11;

        using requested_type = emu::not_default_or<RequestedType, T>;

        using mapper_t = sardine::type_mapper<T>;

        py::class_<mapper_t>(cls, "sardine_mapper")
            .def_static("check", [](const interface::mapping& mapping) -> void {
                EMU_CHECK_ERRC_OR_THROW_LOG(sardine::type_mapper<requested_type>::check(mapping), "mapping check failed");
            })
            .def("__init__", [](url u ) {
                auto mapping = EMU_UNWRAP_RES_OR_THROW_LOG(make_mapping(u.params()),
                    "failed to create mapping from url '{}' params", u);

                return EMU_UNWRAP_RES_OR_THROW_LOG(mapper_from_mapping<T>(mapping),
                    "failed to create type mapper from mapping for type '{}'", emu::type_name<T>);
            })
            .def("__init__", &mapper_t::from)
            .def("from_memory_view", [](mapper_t& mapper, py::memoryview mv) -> T {
                Py_buffer* buffer = PyMemoryView_GET_BUFFER(mv.ptr());

                if (buffer == nullptr)
                    throw std::runtime_error("memoryview is not valid");

                container_b container = {static_cast<byte*>(buffer->buf), static_cast<size_t>(buffer->len), emu::capsule(std::move(mv))};

                return mapper.convert(std::move(container));
            })
            .def_static("as_memory_view", [](const T& value) -> py::memoryview {
                auto bytes = mapper_t::as_bytes(value);

                return py::memoryview::from_buffer( reinterpret_cast<void*>(bytes.data()), bytes.size());
            })
            .def("url_of", [](const T& value) -> url {
                return sardine::url_of_or_throw(value);
            });
    }

} // namespace sardine
