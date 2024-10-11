#pragma once

#include <sardine/url.hpp>
#include <sardine/python/cast/url.hpp>

#include <pybind11/pybind11.h>

namespace sardine
{

    //TODO: change default policy to automatic.
    template<typename RequestedType = emu::use_default, typename T>
    void register_url(pybind11::class_<T> cls, pybind11::return_value_policy policy = pybind11::return_value_policy::reference) {
        using requested_type = emu::not_default_or<RequestedType, T>;
        cls
            .def_static("__from_url__", [policy](url u) -> pybind11::object {
                decltype(auto) res = EMU_UNWRAP_OR_THROW(sardine::from_url<requested_type>(u));

                if constexpr (emu::cpts::specialization_of<decltype(res), std::reference_wrapper>) {
                    return pybind11::cast(res.get(), policy);
                } else {
                    return pybind11::cast(res, policy);
                }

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
                return sardine::url_of(value).value();
            });
    }

} // namespace sardine
