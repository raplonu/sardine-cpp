// #include <sardine/manifest.hpp>
// #include <sardine/error.hpp>
// #include <sardine/mapper.hpp>
// #include <sardine/python/cast/url.hpp>
// #include <sardine/sink.hpp>

// #include <emu/pybind11.hpp>

#include <pybind11/pybind11.h>
#include <pybind11/pytypes.h>
#include <pybind11/numpy.h>

#include <cstddef>
#include <fmt/core.h>

namespace py = pybind11;

namespace sardine
{
    void register_dlpack_types(py::module_ m);
    void register_context(py::module_ m);
    void register_memory(py::module_ m);
//     void register_mapping(py::module_ m);
//     void register_buffer(py::module_ m);
//     void register_package(py::module_ m);

    void register_shm_managed(py::module_ m);
    void register_managed_tensor(py::module_ m);
    void register_cache_tensor(py::module_ m);
    void register_region_host(py::module_ m);
    void register_shm_sync(py::module_ m);
    void register_sequenced(py::module_ m);


} // namespace sardine

PYBIND11_MODULE(_sardine, m) {
    using namespace sardine;
    fmt::print("Hello sardine !!\n");

#if !defined(NDEBUG)
    fmt::print("info: sardine is module compiled in debug mode\n");
#endif

    m.doc() = "pybind11 _sardine plugin";



    register_dlpack_types(m);
    register_context(m);
    register_memory(m.def_submodule("memory", "memory submodule"));
    // register_mapping(m);
    // register_buffer(m);
    // register_package(m);

    auto region = m.def_submodule("region", "region submodule");
    register_region_host(region.def_submodule("host", "host region submodule"));
    auto managed = region.def_submodule("managed", "managed submodule");
    register_shm_managed(managed);
    register_managed_tensor(managed);

    register_cache_tensor(m.def_submodule("cache", "cache submodule"));

    register_shm_sync(m.def_submodule("sync", "sync submodule"));

    // Must run after register_context (creates the sequenced submodule + Context)
    // and register_region_host (registers the memory issuers the ring wraps).
    register_sequenced(m);


    // m.def("bytes_from_url", [](url url) -> py::memoryview {
    //     auto [view, capsule] = EMU_UNWRAP_RES_OR_THROW(detail::bytes_from_url(url, emu::dlpack::device_type_t::kDLCPU)).as_pair();

    //     sardine::sink(std::move(capsule));

    //     return py::memoryview::from_buffer( reinterpret_cast<void*>(view.data()), view.size());
    // }, py::arg("url"));

    // m.def("url_from_bytes", [](py::memoryview mv) -> url {
    //     Py_buffer* buffer = PyMemoryView_GET_BUFFER(mv.ptr());

    //     if (buffer == nullptr)
    //         throw std::runtime_error("memoryview is not valid");

    //     container_b container = {static_cast<byte*>(buffer->buf), static_cast<size_t>(buffer->len), emu::capsule(std::move(mv))};

    //     return EMU_UNWRAP_RES_OR_THROW(detail::url_from_bytes(container));
    // }, py::arg("mv"));

}
