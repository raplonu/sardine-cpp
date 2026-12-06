#pragma once

// NOTE: do NOT define PYBIND11_DETAILED_ERROR_MESSAGES here. Defining a macro
// that changes how <pybind11/*> compiles in only the TUs that include this
// header (while the rest of the extension compiles pybind11 without it) makes
// pybind11's inline functions/types differ across TUs. Under the module's LTO
// build that ODR mismatch corrupts the heap and crashes at import. If detailed
// pybind errors are wanted, define it uniformly for the whole target instead.

#include <sardine/utility.hpp>
#include <sardine/mapping_descriptor/type_mapper.hpp>
#include <sardine/buffer/base.hpp>

#include <emu/pybind11.hpp>
#include <emu/pybind11/numpy.hpp>
#include <emu/pybind11/cast/detail/capsule.hpp>

#include <pybind11/pybind11.h>
#include <pybind11/numpy.h>
#include <pybind11/eval.h>
#include <pybind11/stl.h>

#include <span>
#include <type_traits>

namespace sardine
{

    namespace py = pybind11;

    using np_ndarray = py::array;

    inline bool is_strided(const np_ndarray& arr) {
        // Get the strides and shape of the array
        auto strides = arr.strides();
        auto shape = arr.shape();
        auto itemsize = arr.itemsize();

        // Check if the array is contiguous by comparing strides to the expected layout
        size_t expected_stride = itemsize;
        for (ssize_t i = arr.ndim() - 1; i >= 0; --i) {
            if (strides[i] != expected_stride) {
                return true; // The array is strided
            }
            expected_stride *= shape[i];
        }

        // If all strides match the expected contiguous layout, the array is not strided
        return false;
    }

    // This is a fake array pointer that will be used to compute change of the shape
    // of the input array.
    // When the value is 0 or NULL, py::array will reallocate the memory. that make
    // offset invalid. That is why we are adding this offset at the creation
    // and subtracting it afterward.
    constexpr static size_t fake_ptr = 1;

    // np_ndarray is the numpy counterpart of the mdspan/range mappers: it maps a
    // manifest's mapping_descriptor (dtype + extents + byte strides + offset) to a
    // zero-copy numpy view over package bytes. Conforms to the reader-side mapper
    // contract (type / check / from_mapping / convert / mapping) so that
    // sardine::mapper_from_mapping<np_ndarray> and buffer::producer/consumer<np_ndarray>
    // work in the same way as they do for C++ value types.
    template<>
    struct type_mapper< np_ndarray >
    {
        using type        = np_ndarray;
        using value_type  = np_ndarray;
        using access_type = np_ndarray;

        // Metadata-only array: carries dtype + shape + byte strides, with a
        // sentinel data pointer that is never dereferenced. convert() rebuilds a
        // real view over the package bytes from this metadata.
        np_ndarray fake_array;
        size_t offset_ = 0; // byte offset of the view's first element into the buffer.

        // numpy can faithfully represent any numeric dtype/shape/stride carried by
        // a manifest, so there is nothing to reject up front.
        static std::error_code check(const interface::mapping_descriptor&) {
            return errc::success;
        }

        static result< type_mapper > from_mapping(const interface::mapping_descriptor& md) {
            auto extents = md.extents();
            std::vector<size_t> shape(extents.begin(), extents.end());

            std::vector<int64_t> strides;
            if (md.is_strided()) {
                auto md_strides = md.strides();
                strides.assign(md_strides.begin(), md_strides.end());
            }

            np_ndarray fake_array(
                emu::pybind11::numpy::to_dtype(md.data_type()),
                std::move(shape), std::move(strides),
                reinterpret_cast<void*>(fake_ptr),
                py::str() // dummy base: prevents numpy from reallocating / reading fake_ptr.
            );

            return type_mapper{ std::move(fake_array), md.offset() };
        }

        static type_mapper from(const np_ndarray& array) {
            const auto rank = array.ndim();

            std::vector<size_t> shape(rank), strides(rank);
            std::copy_n(array.shape(), rank, shape.begin());
            std::copy_n(array.strides(), rank, strides.begin());

            np_ndarray fake_array(
                array.dtype(),
                std::move(shape), std::move(strides),
                reinterpret_cast<void*>(fake_ptr),
                py::str()
            );

            return type_mapper{ std::move(fake_array), 0 };
        }

        np_ndarray convert(span_b buffer) const {
            const auto rank = fake_array.ndim();

            std::vector<ssize_t> shape(rank), strides(rank);
            std::copy_n(fake_array.shape(), rank, shape.begin());
            std::copy_n(fake_array.strides(), rank, strides.begin());

            void* data = reinterpret_cast<void*>(buffer.data() + offset_);

            // Non-owning view: the backing memory is kept alive by the sardine
            // context that owns the package (see keep_alive in the buffer readers),
            // so the array must not free it. The inert capsule base still suppresses
            // numpy's copy-on-construct, yielding a true zero-copy view into shm.
            py::capsule base(data, [](void*) {});

            return np_ndarray(
                fake_array.dtype(),
                std::move(shape), std::move(strides),
                data, base
            );
        }

        template<typename TT>
        static auto as_bytes(TT&& array) {
            byte* ptr = reinterpret_cast<byte*>(array.mutable_data());

            return emu::as_writable_bytes(std::span{ptr, static_cast<size_t>(array.size())});
        }

        default_mapping_descriptor mapping() const {
            std::vector<size_t> extents; extents.resize(fake_array.ndim());
            for (size_t i = 0; i < fake_array.ndim(); ++i)
                extents[i] = fake_array.shape(i);

            std::vector<size_t> strides;
            if (is_strided(fake_array)) {
                strides.resize(fake_array.ndim());
                for (size_t i = 0; i < fake_array.ndim(); ++i)
                    strides[i] = fake_array.strides(i);
            }

            return default_mapping_descriptor(
                  /* extents = */ std::move(extents),
                  /* strides = */ std::move(strides),
                  /* data_type = */ emu::pybind11::numpy::from_dtype(fake_array.dtype()),
                  /* offset = */ offset_,
                  /* is_const = */ false
            );
        }
    };

} // namespace sardine
