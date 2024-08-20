#pragma once

#include <sardine/shm/region/host.hpp>

#include <pybind11/pybind11.h>

namespace py = pybind11;

namespace sardine::cast::host
{

    py::handle to_handle(const shm::region::host_handle& u);

    emu::optional<shm::region::host_t> from_handle(py::handle h);

} // namespace sardine::cast::host

template<>
struct pybind11::detail::type_caster< sardine::shm::region::host_t >
{

    PYBIND11_TYPE_CASTER(sardine::shm::region::host_handle, const_name("region_host"));

    bool load(handle src, bool) {
        return sardine::cast::host::from_handle(src)
            .map([&](auto && new_value) -> bool {
                value = emu::mv(new_value);
                return !PyErr_Occurred();
            })
            .value_or(false);
    }

    static pybind11::handle cast(sardine::shm::region::host_handle& value, pybind11::return_value_policy /* policy */, pybind11::handle) {
        return sardine::cast::host::to_handle(value);
    }
};
