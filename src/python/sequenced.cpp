#include <sardine/ring.hpp>
#include <sardine/sequenced.hpp>
#include <sardine/region/host.hpp>
#include <sardine/buffer/issuer.hpp>
#include <sardine/mapping_descriptor/default_mapping.hpp>

#include <sardine/python/type_mapper.hpp>   // type_mapper<np_ndarray> + np_ndarray alias
#include <sardine/python/buffer_helper.hpp>
#include <sardine/python/cast/json.hpp>

#include <emu/pybind11/numpy.hpp>

#include <pybind11/pybind11.h>
#include <pybind11/numpy.h>
#include <pybind11/stl.h>

#include <span>
#include <vector>

namespace py = pybind11;

namespace sardine
{

namespace
{

    // Add a RingIssuer constructor that wraps a concrete memory issuer. The ring
    // issuer copies the payload issuer by value (it type-erases it behind a
    // std::function), so we need one overload per concrete issuer type rather
    // than a single one over the abstract memory::issuer base.
    template<typename MemoryIssuer>
    void add_ring_init(py::class_<ring::ring_issuer, buffer::issuer>& cls)
    {
        using namespace py::literals;

        cls.def(py::init(
            [](MemoryIssuer payload, size_t buffer_nb, ring::next_policy policy,
               size_t offset, size_t stride) {
                return ring::ring_issuer(std::move(payload), buffer_nb, policy, offset, stride);
            }),
            "payload"_a, "buffer_nb"_a,
            "policy"_a = ring::next_policy::check_next,
            "offset"_a = 0, "stride"_a = std::dynamic_extent);
    }

} // namespace

    void register_sequenced(py::module_ m)
    {
        using namespace py::literals;

        // Shares the submodule already created by register_context (which put
        // sequenced.Context here); def_submodule returns the existing one.
        auto seq = m.def_submodule("sequenced", "sequenced submodule");

        py::enum_<ring::next_policy>(seq, "NextPolicy")
            .value("last", ring::next_policy::last)
            .value("next", ring::next_policy::next)
            .value("check_next", ring::next_policy::check_next)
            .export_values();

        // Buffer-side issuer base. Mirrors memory.Issuer.make_manifest: it takes an
        // already-computed numpy-style mapping (extents / byte strides / byte
        // offset) and emits the manifest describing one ring slot's view. The
        // backing-region size is derived by the concrete issuer (e.g. the ring
        // sizes each slot from the mapping span and multiplies by buffer_nb).
        py::class_<buffer::issuer>(seq, "Issuer")
            .def_property_readonly("scheme",
                [](const buffer::issuer& self) { return std::string(self.scheme()); })
            .def("make_manifest",
                [](const buffer::issuer& self,
                   std::vector<size_t> extents,
                   std::vector<size_t> strides,
                   py::dtype dtype,
                   size_t offset,
                   bool is_const) -> json::object
                {
                    default_mapping_descriptor descriptor(
                        std::move(extents), std::move(strides),
                        emu::pybind11::numpy::from_dtype(dtype), offset, is_const);

                    return self.make_manifest(descriptor);
                },
                "extents"_a, "strides"_a, "dtype"_a,
                "offset"_a = 0, "is_const"_a = false);

        // A ring issuer wraps a memory issuer (the payload storage) and turns it
        // into a rotating buffer of `buffer_nb` slots.
        py::class_<ring::ring_issuer, buffer::issuer> ring_issuer(seq, "RingIssuer");
        add_ring_init<region::host::shm_issuer>(ring_issuer);
        add_ring_init<region::host::file_issuer>(ring_issuer);
        add_ring_init<region::host::local_issuer>(ring_issuer);

        // Reader-side tensor endpoints. One np_ndarray instantiation covers every
        // numeric dtype: the dtype travels in the manifest, so the Python
        // sequenced.make_manifest tensor special case picks it, not the C++ type.
        using tensor_helper = buffer_helper<np_ndarray, sequenced::context>;
        tensor_helper::register_producer(seq, "Producer");
        tensor_helper::register_consumer(seq, "Consumer");
    }

} // namespace sardine
