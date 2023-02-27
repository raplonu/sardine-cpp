#include <pybind11/pybind11.h>

#include <sardine/cast/url.hpp>

void register_ipc_json_shm_manager(py::module& m);
void register_json_shm(py::module& m);

sardine::url get_url() {
    return sardine::url(boost::urls::parse_uri("http://www.example.com").value());
}

void set_url(sardine::url u) {
    fmt::print("url: {}\n", u);
}

PYBIND11_MODULE(_sardine, m) {
    m.doc() = "pybind11 _sardine plugin";

    register_ipc_json_shm_manager(m);
    register_json_shm(m);

    m.def("get_url", &get_url);
    m.def("set_url", &set_url);
}