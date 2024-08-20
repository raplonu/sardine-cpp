#include <pybind11/pybind11.h>

#include <sardine/python/cast/url.hpp>
// #include <sardine/utility.hpp>
// #include <sardine/value.hpp>

#include <emu/pybind11.hpp>

#include <cstddef>
#include <fmt/core.h>

namespace py = pybind11;

void register_context(py::module_ m);
void register_url(py::module_ m);
// void register_shm_managed(py::module_ m);
// void register_shm_json(py::module_ m);
// void register_shm_semaphore(py::module_ m);
void register_region_host(py::module_ m);
// void register_region_device(py::module_m);

void register_buffer(py::module_ m);

PYBIND11_MODULE(_sardine, m) {
    m.doc() = "nanobind _sardine plugin";

    m.def("fun", [](){
        fmt::print("fun!!\n");
    }, "A function!!");

    // m.def("url_of", [](py::object obj) -> py::object {
    //     if (py::hasattr(obj, "__url_of__"))
    //         return obj.attr("__url_of__")();
    //     else
    //         throw std::runtime_error(fmt::format("{} does not have __url_of__", obj.get_type()));
    // });
    // m.def("from_url", [](py::object url, py::object type) -> py::object {
    //     if (pybind11::hasattr(type, "__from_url__"))
    //         return type.attr("__from_url__")(url);
    //     else
    //         throw std::runtime_error(fmt::format("{} does not have __from_url__", type));
    // });

    register_context(m);
    register_url(m);

    // register_shm_managed(m.def_submodule("managed", "managed submodule"));
    // register_shm_json(m.def_submodule("json", "json submodule"));
    // register_shm_semaphore(m.def_submodule("semaphore", "semaphore submodule"));

    auto region = m.def_submodule("region", "region submodule");
    register_region_host(region.def_submodule("host", "host region submodule"));
    // register_shm_region_device(region.def_submodule("device", "device region submodule"));

    register_buffer(m);
}
