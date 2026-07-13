#include <sardine/region/managed.hpp>

#include <pybind11/pybind11.h>

namespace py = pybind11;

namespace sardine
{

    void register_shm_managed(py::module_ m)
    {
        using namespace py::literals;
        using region::managed_t;


        py::class_<region::managed::pointer_issuer>(m, "PointerIssuer");

        py::class_<region::managed::named_value_t>(m, "named_value")
            .def_property_readonly("name", &region::managed::named_value_t::name);

        py::class_<region::managed::named_range>(m, "named_range")
            .def("__len__", &region::managed::named_range::size)
            .def("__iter__", [](region::managed::named_range& range) {
                    return py::make_iterator(range.begin(), range.end());
                }, py::keep_alive<0, 1>())
        ;

        py::class_<managed_t> managed(m, "Managed");

        managed
            .def_property_readonly("named", [](managed_t& managed) {
                return managed.named();
            }, py::keep_alive<0, 1>())
            .def("__repr__", [](managed_t& managed) {
                auto total = managed.shm().get_size();
                auto used = total - managed.shm().get_free_memory();
                return fmt::format("sardine.shm.managed: used {}/{}", used, total);
            })
            .def_property_readonly("memory_available", [](managed_t& managed) { return managed.shm().get_free_memory();})
            .def_property_readonly("memory_total",     [](managed_t& managed) { return managed.shm().get_size(); })
            .def_property_readonly("memory_used",      [](managed_t& managed) {
                return managed.shm().get_size() - managed.shm().get_free_memory();
            })
        ;

        m.def("open",           &region::managed::open,           "name"_a                       );
        m.def("create",         &region::managed::create,         "name"_a, "initial_count"_a = 1);
        m.def("open_or_create", &region::managed::open_or_create, "name"_a, "initial_count"_a = 1);

    }

} // namespace sardine
