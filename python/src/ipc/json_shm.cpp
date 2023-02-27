#include <sardine/ipc/json.hpp>

#include <pybind11/pybind11.h>

namespace py = pybind11;

void register_ipc_json_shm_manager(py::module& m)
{
    py::class_<sardine::ipc::JsonManager>(m, "JsonManager")
        .def("open", &sardine::ipc::JsonManager::open)
        .def("create", &sardine::ipc::JsonManager::create)
        .def("open_or_create", &sardine::ipc::JsonManager::open_or_create);
    m.add_object("json_manager", py::cast(&sardine::ipc::JsonManager::instance()));
    // m.def_property_readonly_static("instance", [](py::object) { return &sardine::ipc::JsonManager::instance(); });
        // .def_static("instance", &sardine::ipc::JsonManager::instance, py::return_value_policy::reference);
}