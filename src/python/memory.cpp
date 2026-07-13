#include <sardine/memory/factory.hpp>

#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

namespace py = pybind11;

namespace sardine
{

    void register_memory(py::module_ m)
    {
        py::class_<memory::issuer>(m, "Issuer")
            .def_property_readonly("scheme", &memory::issuer::scheme)
        ;
    }

} // namespace sardine
