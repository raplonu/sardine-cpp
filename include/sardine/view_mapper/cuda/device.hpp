#pragma once

#include <sardine/view_mapper/base.hpp>

#include <emu/cuda/device/span.hpp>

namespace sardine
{
    template<typename T>
    struct view_mapper< emu::cuda::device::span<T> >
    {
        using view_type = emu::cuda::device::span<T>;
        using source_type = std::span<T>; // no location aware span.
        using value_type = T;

        /**
         * @brief This fake span is used to keep track of the offset and size
         *
         * It should never be used to access the data, only to compute the subspan ibn the convert method.
         *
         */
        std::span<std::byte> fake_span;

        static result< view_mapper > create(const interface::mapping_descriptor& f) {
            size_t size = 1;
            for (auto e : f.extents()) size *= e;

            if (f.is_strided()) {
                //TODO: check if strides are c contiguous
            }
            return view_mapper{f.offset(), size};
        }

        static view_mapper from_view(const view_type& value) {
            return view_mapper(0, value.size());
        }

        view_mapper(size_t offset, size_t size)
            : fake_span(reinterpret_cast< std::byte* >(offset), size)
        {}

        view_mapper(const view_mapper& other) = default;

        size_t size() const { return fake_span.size(); }
        size_t offset() const { return reinterpret_cast<size_t>(fake_span.data()); }
        size_t lead_stride() const { return 1; }

        view_type convert(span_b buffer) const {
            return emu::as_t<T>(buffer).subspan(offset(), size());
        }

        source_type source_convert(span_b buffer) const {
            return emu::as_t<T>(buffer).subspan(offset(), size());
        }

        view_mapper<T> close_lead_dim() const {
            return {offset()};
        }

        // void copy(std::span<const T> src, std::span<T> dst) const {
        //     std::ranges::copy(src, dst.begin()); // ! doesn't work with cuda span
        // }

        void update_url(url& u) const {
            auto params = u.params();

            params.set(offset_key, std::to_string(offset()));
            params.set(extent_key, fmt::format("[{}]", size()));
        }

        // static constexpr span_b as_span_of_bytes(std::span<T> value) {
        //     return std::as_writable_bytes(value);
        // }

        // static constexpr span_cb as_span_of_bytes(std::span<const T> value) {
        //     return std::as_bytes(value);
        // }

    protected:
        //! WARNING, offset and size input are probably in element but members are in bytes !
        // possible to fix that
        view_mapper subspan(size_t new_offset_in_bytes, size_t new_size_in_bytes) const {

            // let span do the computation to get the new subspan.
            auto sv = fake_span.subspan(new_offset_in_bytes, new_size_in_bytes);

            // sv.data() is the new offset and sv.size() is the new size.
            return {reinterpret_cast<size_t>(sv.data()), sv.size()};
        }
    };

    //TODO: impl for cuda::device::mdspan

} // namespace sardine
