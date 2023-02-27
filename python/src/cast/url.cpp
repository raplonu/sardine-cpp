#include <sardine/cast/url.hpp>
#include <emu/pybind11.h>

namespace sardine::cast
{

    py::module parse_module() {
        py::module parse = py::module::import("urllib.parse");
        return parse;
    }

    py::handle to_handle(const url& u) {
        return parse_module().attr("urlparse")(fmt::to_string(u)).inc_ref();
    }

    emu::optional_t<url> from_handle(py::handle h) {
        if (not h.is_none()) {
            py::str s;
            fmt::print("type of {} is {}\n", h, h.get_type());

            if      (py::isinstance(h, parse_module().attr("ParseResult")) )
                s = h.attr("geturl")();
            else if (py::isinstance<py::str>(h))
                s = py::str(h);
            else
                return emu::nullopt;

            auto result = boost::urls::parse_uri(s.cast<std::string_view>());
            if (result.has_value()) {
                return url(result.value());
            }
        }
        return emu::nullopt;
    }

} // namespace sardine::cast
