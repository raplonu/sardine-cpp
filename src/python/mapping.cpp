#include <sardine/mapping_descriptor/interface.hpp>
#include <sardine/mapping_descriptor/default_mapping.hpp>
#include <emu/pybind11/numpy.hpp>
#include <sardine/python/cast/url.hpp>

#include <emu/pybind11.hpp>
#include <emu/pybind11/cast/span.hpp>

#include <pybind11/pybind11.h>

namespace py = pybind11;

namespace sardine
{

    void register_mapping(py::module_ m)
    {

        py::class_<interface::mapping_descriptor>(m, "Mapping")
            .def_property_readonly("extents", &interface::mapping_descriptor::extents)
            .def_property_readonly("is_strided", &interface::mapping_descriptor::is_strided)
            .def_property_readonly("strides", &interface::mapping_descriptor::strides)
            .def_property_readonly("data_type", &interface::mapping_descriptor::data_type)
            .def_property_readonly("dtype", [](const interface::mapping_descriptor& m) {
                return emu::pybind11::numpy::to_dtype(m.data_type());
            })
            .def_property_readonly("offset", &interface::mapping_descriptor::offset)
            .def_property_readonly("is_const", &interface::mapping_descriptor::is_const)
            .def_property_readonly("item_size", &interface::mapping_descriptor::item_size);

        py::class_<default_mapping_descriptor, interface::mapping_descriptor>(m, "DefaultMapping")
            .def(py::init<std::vector<size_t>, std::vector<size_t>, data_type_ext_t, size_t, bool>());

    }

} // namespace sardine
