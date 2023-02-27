#pragma once

#include <sardine/type/url.hpp>

#include <emu/optional.h>

#include <pybind11/pybind11.h>

namespace py = pybind11;

namespace sardine::cast
{

    py::handle to_handle(const url& u);
    emu::optional_t<url> from_handle(py::handle h);

} // namespace sardine::cast

template<>
struct pybind11::detail::type_caster< sardine::url >
{

    PYBIND11_TYPE_CASTER(sardine::url, const_name("url"));

    bool load(handle src, bool) {
        return sardine::cast::from_handle(src)
            .map([&](auto && new_value) -> bool {
                value = emu::mv(new_value);
                return !PyErr_Occurred();
            })
            .value_or(false);
    }

    static pybind11::handle cast(sardine::url value, pybind11::return_value_policy /* policy */, pybind11::handle) {
        return sardine::cast::to_handle(value);
    }
};
