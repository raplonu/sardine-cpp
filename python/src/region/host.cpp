#include <sardine/region/host.hpp>
#include <sardine/region/host/manager.hpp>

#include <emu/pybind11/cast/span.hpp>
#include <emu/pybind11/cast/cstring_view.hpp>

// #include <pybind11/stl/string.h>
// #include <pybind11/pybind11.h>
// #include <pybind11/numpy.h>

namespace py = pybind11;

void register_region_host(py::module_ m)
{
    //TODO: returns data as memoryview instead.

    m.def("open", [](std::string name) -> std::span<uint8_t> {
        return emu::as_t<uint8_t>(sardine::region::host::open(name));
    }, py::arg("name"));

    m.def("create", [](std::string name, std::size_t size) -> std::span<uint8_t> {
        return emu::as_t<uint8_t>(sardine::region::host::create(name, size));
    }, py::arg("name"), py::arg("size"));

    m.def("open_or_create", [](std::string name, std::size_t size) -> std::span<uint8_t> {
        return emu::as_t<uint8_t>(sardine::region::host::open_or_create(name, size));
    }, py::arg("name"), py::arg("size"));


}
