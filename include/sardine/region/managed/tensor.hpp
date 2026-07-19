#pragma once

/// @file
/// Store a DLPack `DLTensor` (alias `emu::dlpack::tensor_t`) inside a boost::interprocess
/// managed shared-memory segment.
///
/// A `DLTensor` holds raw pointers (`data`, `shape`, `strides`). A managed segment maps at a
/// different base virtual address in every process, so raw pointers cannot be persisted. The
/// `managed_adaptor<DLTensor>` specialization below therefore stores a shm-friendly mirror
/// (`shm_tensor`) whose pointers are `boost::interprocess::offset_ptr` (self-relative offsets that
/// resolve correctly regardless of the mapping base), and reconstructs a plain `DLTensor` view —
/// with pointers valid in the *current* process — on `create`/`from_region`.
///
/// The tensor is always physically contiguous; rather than persisting a full strides array, the
/// memory-layout order (row-major C vs column-major Fortran) is captured by a single `layout_order`
/// flag. Concrete strides are synthesized from `shape` + the flag at the point of use (e.g. when
/// building the numpy view). `DLTensor::strides` from `from_region` is left null (contiguous); the
/// authoritative layout is `shm_tensor::order`.

#include <sardine/region/managed.hpp>
#include <sardine/region/managed/utility.hpp>

#include <emu/detail/dlpack_types.hpp>

#include <algorithm>
#include <cstring>

namespace sardine::region::managed
{

    /// Physical memory-layout order of a contiguous tensor.
    enum class layout_order : uint8_t
    {
        c       = 0,  ///< row-major (C order)
        fortran = 1,  ///< column-major (Fortran order)
    };

    /// shm-friendly mirror of `DLTensor`. The `data` and `shape` arrays are held by
    /// `boost::interprocess` `unique_ptr`s (self-relative offset_ptr storage + a segment-aware
    /// deleter), so the struct both survives remapping at a different base address AND owns its
    /// sub-allocations: destroying the header frees them automatically. The tensor is always
    /// physically contiguous; `order` records whether that contiguity is row- or column-major,
    /// replacing a persisted strides array.
    struct shm_tensor
    {
        unique_ptr<std::byte>    data;        ///< owns the data buffer inside the segment
        emu::dlpack::device_t    device;      ///< {kDLCPU, 0} for host managed shm
        int32_t                  ndim;
        emu::dlpack::data_type_t dtype;
        unique_ptr<int64_t>      shape;       ///< owns int64[ndim]
        layout_order             order;       ///< row-major (C) or column-major (Fortran)
        uint64_t                 byte_offset;
    };

    /// Bytes occupied by a single element of `dt` (matches DLPack's GetDataSize element size).
    inline size_t dl_itemsize(emu::dlpack::data_type_t dt) {
        return (size_t(dt.bits) * dt.lanes + 7) / 8;
    }

} // namespace sardine::region::managed

namespace sardine::region::managed::spe
{

    template<>
    struct managed_adaptor<emu::dlpack::tensor_t> : default_managed_adaptor<emu::dlpack::tensor_t>
    {
        using T = emu::dlpack::tensor_t; // DLTensor

        /// Allocate a contiguous tensor named `name` with the given layout order.
        ///
        /// Storage: a named `shm_tensor` header owning two segment arrays — `shape` (int64[ndim])
        /// and `data` (byte[nbytes]) — each constructed anonymously and wrapped in a boost
        /// `unique_ptr`. The layout order (C/Fortran) is recorded in the header; concrete strides
        /// are synthesized by the consumer from `shape` + `order`.
        static auto create(managed_t& shm, char_ptr_holder_t name,
                           emu::dlpack::data_type_t dtype, std::span<const int64_t> extents,
                           layout_order order = layout_order::c) -> T
        {
            auto& seg = shm.segment_manager();
            const int32_t ndim = static_cast<int32_t>(extents.size());

            size_t nelems = 1;
            for (auto e : extents) nelems *= static_cast<size_t>(e);
            const size_t nbytes = nelems * dl_itemsize(dtype);

            // Anonymous segment arrays; value-initialized (shape zeroed, then filled; data zeroed).
            auto* shape_ptr = seg.construct<int64_t>(anonymous_instance)[ndim]();
            std::copy(extents.begin(), extents.end(), shape_ptr);
            auto* data_ptr = seg.construct<std::byte>(anonymous_instance)[nbytes]();

            // The boost deleter has no default ctor, so build the unique_ptrs (with their
            // segment-aware deleters) and move them into the header — which then owns the arrays.
            auto* hdr = seg.construct<shm_tensor>(name)(shm_tensor{
                .data        = bi::make_managed_unique_ptr(data_ptr, shm.shm()),
                .device      = emu::dlpack::device_t{emu::dlpack::device_type_t::kDLCPU, 0},
                .ndim        = ndim,
                .dtype       = dtype,
                .shape       = bi::make_managed_unique_ptr(shape_ptr, shm.shm()),
                .order       = order,
                .byte_offset = 0,
            });

            return view_of(*hdr);
        }

        static auto exist(const managed_t& shm, char_ptr_holder_t name) -> bool {
            return shm.segment_manager().find<shm_tensor>(name).first != nullptr;
        }

        static auto destroy(managed_t& shm, char_ptr_holder_t name) -> bool {
            // Destroying the header runs the unique_ptr destructors, freeing the data/shape arrays.
            return shm.segment_manager().destroy<shm_tensor>(name);
        }

        static auto from_region(const managed_t&, span_b region) -> T {
            return view_of(*reinterpret_cast<shm_tensor*>(region.data()));
        }

        /// Minimal manifest support: the byte region backing the tensor's data.
        static auto region_of(const T& value) -> span_cb {
            size_t nelems = 1;
            for (int i = 0; i < value.ndim; ++i) nelems *= static_cast<size_t>(value.shape[i]);
            return { static_cast<const std::byte*>(value.data), nelems * dl_itemsize(value.dtype) };
        }

    private:

        /// Reconstruct a `DLTensor` whose pointers are resolved to raw addresses valid in the
        /// current process's mapping. Valid only while the segment stays mapped (the caller keeps
        /// the owning `managed_t`/shm alive). `strides` is left null (physically contiguous); the
        /// layout order is carried by `shm_tensor::order`.
        static auto view_of(shm_tensor& h) -> T {
            // unique_ptr::get() yields the offset_ptr; its .get() yields the raw in-process address.
            return T{
                .data        = static_cast<void*>(h.data.get().get()),
                .device      = h.device,
                .ndim        = h.ndim,
                .dtype       = h.dtype,
                .shape       = h.shape.get().get(),
                .strides     = nullptr,
                .byte_offset = h.byte_offset,
            };
        }

    };

} // namespace sardine::region::managed::spe
