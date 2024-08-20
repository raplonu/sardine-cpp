#include <sardine/url.hpp>
#include <sardine/python/accessor.hpp>
#include <sardine/python/cast/url.hpp>

#include <emu/pybind11.hpp>

#include <pybind11/pybind11.h>
#include <pybind11/numpy.h>

#include <fmt/core.h>

namespace py = pybind11;
namespace sa = sardine;

void register_url(py::module_ m) {

    m.def("from_url", [](sa::url url, py::object type) -> py::object {
        if (py::hasattr(type, "__from_url__"))
            return type.attr("__from_url__")(url);

        if (auto view = sa::bytes_from_url(url); view) {
            if (auto md = sa::make_md_descriptor(url.params()); md) {
                if ( py::isinstance<sa::py_array>(type) ) {
                    auto array = py::cast<sa::py_array>(type);

                    if( auto ac = sa::accessor< sa::py_array >::create(*md, array.dtype()); ac) {
                        return ac->convert(*view);
                    }
                }
            }
        }
        throw std::runtime_error("ERROR");
    });

    // m.def("url_of", [](py::object obj) -> py::object {
    //     if (py::hasattr(obj, "__url_of__"))
    //         return obj.attr("__url_of__")();
    //     else
    //         throw std::runtime_error(fmt::format("{} does not have __url_of__", obj.type()));
    // });

    m.def("url_of", [](py::array obj, bool allow_local) -> sa::url {
        return sardine::url_of(obj, allow_local).map_error(sa::throw_error).value();
    }, py::arg("obj"), py::arg("allow_local") = false);

}
