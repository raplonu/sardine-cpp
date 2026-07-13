#include <emu/assert.hpp>
#include <sardine/region/host.hpp>

#include <emu/pybind11/cast/span.hpp>
#include <emu/pybind11/cast/cstring_view.hpp>
#include <sardine/python/cast/uuid.hpp>

#include <pybind11/stl.h>

namespace py = pybind11;

namespace sardine
{

    void register_region_host(py::module_ m)
    {
        {
            auto shm = m.def_submodule("shm", "shm submodule");

            shm.def("open", [](std::string name, bool read_only) -> container_b {
                return region::host::open_shm(name, read_only);
            }, py::arg("name"), py::arg("read_only") = false);

            shm.def("create", [](std::string name, std::size_t size, bool read_only) -> container_b {
                return region::host::create_shm(name, size, read_only);
            }, py::arg("name"), py::arg("size"), py::arg("read_only") = false);

            shm.def("open_or_create", [](std::string name, std::size_t size, bool read_only) -> container_b {
                return region::host::open_or_create_shm(name, size, read_only);
            }, py::arg("name"), py::arg("size"), py::arg("read_only") = false);
        }
        {
            auto file = m.def_submodule("file", "file submodule");

            file.def("open", [](std::string name, bool read_only) -> container_b {
                return region::host::open_file(name, read_only);
            }, py::arg("name"), py::arg("read_only"));

            file.def("create", [](std::string name, std::size_t size, bool read_only) -> container_b {
                return region::host::create_file(name, size, read_only);
            }, py::arg("name"), py::arg("size"), py::arg("read_only"));

            file.def("open_or_create", [](std::string name, std::size_t size, bool read_only) -> container_b {
                return region::host::open_or_create_file(name, size, read_only);
            }, py::arg("name"), py::arg("size"), py::arg("read_only"));
        }
        {
            auto local = m.def_submodule("local", "local (anonymous shared memory) submodule");

            local.def("open", [](uuid tag) -> container_b {
                return region::host::open_local(tag);
            }, py::arg("tag"));

            local.def("create", [](uuid tag, std::size_t size) -> container_b {
                return region::host::create_local(tag, size);
            }, py::arg("tag"), py::arg("size"));

            local.def("open_or_create", [](uuid tag, std::size_t size) -> container_b {
                return region::host::open_or_create_local(tag, size);
            }, py::arg("tag"), py::arg("size"));
        }

    }

} // namespace sardine
