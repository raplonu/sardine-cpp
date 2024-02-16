#pragma once

#include <sardine/value.hpp>
#include <sardine/python/cast/url.hpp>

#include <nanobind/nanobind.h>

namespace sardine
{

    //TODO: change default policy to automatic.
    template<typename RequestedType = emu::use_default, typename T>
    void register_url(nanobind::class_<T> cls, nanobind::rv_policy policy = nanobind::rv_policy::reference) {
        using requested_type = emu::not_default_or<RequestedType, T>;
        cls
            .def_static("__from_url__", [policy](url u) -> nanobind::object {
                return py::cast(sardine::from_url<requested_type>(u), policy);
                // auto scheme = u.scheme();

                // if (scheme == json::url_scheme) {
                //     // only compile if branch if T is json parsable.
                //     if constexpr ( cpts::json_parsable<T> )
                //         return py::cast(json::from_url<T>(u), policy);
                //     else
                //         throw std::runtime_error(fmt::format("Type {} not supported by json", type_name_v<T>));
                // }
                // if (scheme == managed::url_scheme)
                //     // T is always parsable from managed.
                //     return py::cast(managed::from_url<T>(u), policy);

                // throw std::runtime_error(fmt::format("scheme {} not supported", scheme));
            })
            .def("__url_of__", [](const T& value) -> url {
                return sardine::url_of(value);
            });
    }

} // namespace sardine
