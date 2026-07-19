#include <sardine/region/managed.hpp>
#include <sardine/region/managed/tensor.hpp>
#include <sardine/region/cache.hpp>

#include <emu/error.hpp>
#include <emu/pybind11/numpy.hpp>
#include <emu/pybind11/cast/detail/capsule.hpp>
#include <emu/pybind11/cast/cstring_view.hpp>

#include <pybind11/pybind11.h>
#include <pybind11/numpy.h>
#include <pybind11/stl.h>

#include <cstdint>
#include <exception>
#include <string>
#include <vector>

namespace py = pybind11;

namespace sardine
{

    using np_ndarray = py::array;

    namespace
    {
        // Convert a numpy dtype to a DLTensor dtype, rejecting anything this backend cannot store
        // or faithfully hand back. Validated up front (before allocation) so create() never leaves
        // a half-built tensor behind. Rejects:
        //   - non-numeric dtypes (object/string/void/structured -> kDLOpaqueHandle),
        //   - element widths that do not fit DLTensor::dtype.bits (a uint8_t), e.g. complex256,
        //   - dtypes with no numpy round-trip (unsupported bit widths / lanes != 1).
        emu::dlpack::data_type_t data_type_of(const py::dtype& dtype) {
            namespace dl = emu::dlpack;
            auto ext = emu::pybind11::numpy::from_dtype(dtype);

            const auto name = py::cast<std::string>(py::str(py::handle(dtype)));

            // object/string/void/structured dtypes have no numeric DLPack equivalent.
            EMU_TRUE_OR_THROW_WHAT(
                ext.code != static_cast<uint8_t>(dl::data_type_code_t::kDLOpaqueHandle),
                emu::errc::numeric_dl_data_type_not_supported,
                "dtype '{}' is not a numeric type", name);

            // DLTensor::dtype.bits is a uint8_t; wider elements (e.g. complex256) cannot be stored.
            EMU_TRUE_OR_THROW_WHAT(
                ext.bits != 0 && ext.bits <= 255,
                emu::errc::dlpack_bits_too_large,
                "dtype '{}' has a {}-bit element", name, ext.bits);

            // Must map back to a numpy dtype (rejects unsupported bit widths and lanes != 1).
            try {
                (void) emu::pybind11::numpy::dlpack_type_to_numpy(ext);
            } catch (const std::exception& e) {
                EMU_THROW_WHAT(emu::errc::numeric_dl_data_type_not_supported,
                               "dtype '{}': {}", name, std::string(e.what()));
            }

            return dl::data_type_t{
                .code  = ext.code,
                .bits  = static_cast<uint8_t>(ext.bits),
                .lanes = ext.lanes,
            };
        }

        // Synthesize contiguous byte strides for `shape` in the requested layout order. The tensor
        // is always physically contiguous; only the order (C row-major vs Fortran column-major)
        // distinguishes the stride pattern.
        std::vector<ssize_t> contiguous_byte_strides(const std::vector<ssize_t>& shape, size_t is,
                                                     region::managed::layout_order order) {
            const int ndim = static_cast<int>(shape.size());
            std::vector<ssize_t> strides(ndim);
            ssize_t acc = static_cast<ssize_t>(is);
            if (order == region::managed::layout_order::fortran) {
                for (int i = 0; i < ndim; ++i)      { strides[i] = acc; acc *= shape[i]; }
            } else {
                for (int i = ndim - 1; i >= 0; --i) { strides[i] = acc; acc *= shape[i]; }
            }
            return strides;
        }

        // Build a zero-copy numpy view over a DLTensor whose data lives in a managed segment.
        // The numpy array's base is a capsule owning a copy of the segment's shared_ptr, so the
        // segment stays mapped for as long as the array is alive.
        np_ndarray to_numpy(region::managed_t& shm, const emu::dlpack::tensor_t& t,
                           region::managed::layout_order order) {
            const size_t is = region::managed::dl_itemsize(t.dtype);

            std::vector<ssize_t> shape(t.ndim);
            for (int i = 0; i < t.ndim; ++i)
                shape[i] = static_cast<ssize_t>(t.shape[i]);

            auto strides = contiguous_byte_strides(shape, is, order);

            auto* data = static_cast<std::byte*>(t.data) + t.byte_offset;
            auto base = emu::pybind11::detail::capsule_to_handle(shm.region().capsule());

            return np_ndarray(
                emu::pybind11::numpy::to_dtype(t.dtype),
                std::move(shape), std::move(strides),
                reinterpret_cast<void*>(data),
                base
            );
        }

        region::managed::layout_order order_of(bool fortran) {
            return fortran ? region::managed::layout_order::fortran : region::managed::layout_order::c;
        }

        // Read the stored layout order of an existing tensor named `name`.
        region::managed::layout_order stored_order(region::managed_t& shm, cstring_view name) {
            auto* hdr = shm.segment_manager().find<region::managed::shm_tensor>(name.c_str()).first;
            return hdr != nullptr ? hdr->order : region::managed::layout_order::c;
        }
    } // namespace

    void register_managed_tensor(py::module_ managed)
    {
        using namespace py::literals;
        using region::managed_t;
        using emu::dlpack::tensor_t;

        managed.def("ndarray_shm_create",
            [](managed_t& shm, cstring_view name, std::vector<int64_t> shape, py::dtype dtype, bool fortran) -> np_ndarray {
                auto order = order_of(fortran);
                auto t = shm.create<tensor_t>(name.c_str(), data_type_of(dtype), std::span<const int64_t>(shape), order);
                return to_numpy(shm, t, order);
            }, "shm"_a, "name"_a, "shape"_a, "dtype"_a, "fortran"_a = false);

        managed.def("ndarray_shm_force_create",
            [](managed_t& shm, cstring_view name, std::vector<int64_t> shape, py::dtype dtype, bool fortran) -> np_ndarray {
                auto order = order_of(fortran);
                auto t = shm.force_create<tensor_t>(name.c_str(), data_type_of(dtype), std::span<const int64_t>(shape), order);
                return to_numpy(shm, t, order);
            }, "shm"_a, "name"_a, "shape"_a, "dtype"_a, "fortran"_a = false);

        managed.def("ndarray_shm_open_or_create",
            [](managed_t& shm, cstring_view name, std::vector<int64_t> shape, py::dtype dtype, bool fortran) -> np_ndarray {
                auto order = order_of(fortran);
                auto t = shm.open_or_create<tensor_t>(name.c_str(), data_type_of(dtype), std::span<const int64_t>(shape), order);
                // open_or_create may have reused an existing tensor with a different stored order.
                return to_numpy(shm, t, stored_order(shm, name));
            }, "shm"_a, "name"_a, "shape"_a, "dtype"_a, "fortran"_a = false);

        managed.def("ndarray_shm_open",
            [](managed_t& shm, cstring_view name) -> np_ndarray {
                auto t = shm.open<tensor_t>(name.c_str());
                return to_numpy(shm, t, stored_order(shm, name));
            }, "shm"_a, "name"_a);

        managed.def("ndarray_shm_exist",
            [](managed_t& shm, cstring_view name) -> bool {
                return shm.exist<tensor_t>(name.c_str());
            }, "shm"_a, "name"_a);

        managed.def("ndarray_shm_destroy",
            [](managed_t& shm, cstring_view name) -> void {
                shm.destroy<tensor_t>(name.c_str());
            }, "shm"_a, "name"_a);
    }

    void register_cache_tensor(py::module_ m)
    {
        using namespace py::literals;
        using emu::dlpack::tensor_t;

        // Allocate a numpy array in the process-wide cache pool. The cache is a managed segment
        // under the hood, so the same managed_adaptor<DLTensor> applies; the entry gets an
        // anonymous tag and is kept alive by the cache_manager singleton (and the array's capsule).
        m.def("ndarray_create",
            [](std::vector<int64_t> shape, py::dtype dtype, bool fortran) -> np_ndarray {
                auto order = order_of(fortran);
                auto [t, seg] = cache::request_anon<tensor_t>(
                    data_type_of(dtype), std::span<const int64_t>(shape), order);
                return to_numpy(seg, t, order);
            }, "shape"_a, "dtype"_a, "fortran"_a = false);
    }

} // namespace sardine
