#include <sardine/memory/factory.hpp>
#include <sardine/mapping_descriptor/default_mapping.hpp>
#include <sardine/python/cast/json.hpp>

#include <emu/pybind11.hpp>
#include <emu/pybind11/numpy.hpp>

#include <pybind11/pybind11.h>
#include <pybind11/numpy.h>
#include <pybind11/stl.h>

#include <vector>

namespace py = pybind11;

namespace sardine
{

    void register_memory(py::module_ m)
    {
        py::class_<memory::issuer>(m, "Issuer")
            .def_property_readonly("scheme", &memory::issuer::scheme)
            // Assemble a memory manifest from an already-computed numpy-style
            // mapping. `extents`/`strides`/`offset` are in *bytes* (empty
            // `strides` means contiguous), `total_byte_size` sizes the backing
            // region — which may exceed the view's own span for a sub-view.
            .def("make_manifest",
                [](const memory::issuer& self,
                   std::vector<size_t> extents,
                   std::vector<size_t> strides,
                   py::dtype dtype,
                   size_t total_byte_size,
                   size_t offset,
                   bool is_const) -> json::object
                {
                    default_mapping_descriptor descriptor(
                        std::move(extents), std::move(strides),
                        emu::pybind11::numpy::from_dtype(dtype), offset, is_const);

                    return self.make_manifest(descriptor, total_byte_size);
                },
                py::arg("extents"),
                py::arg("strides"),
                py::arg("dtype"),
                py::arg("total_byte_size"),
                py::arg("offset") = 0,
                py::arg("is_const") = false)
        ;
    }

} // namespace sardine
