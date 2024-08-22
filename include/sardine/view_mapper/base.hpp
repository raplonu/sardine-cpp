#pragma once

#include <sardine/type.hpp>
#include <sardine/type/url.hpp>
#include <sardine/error.hpp>

#include <sardine/mapping/interface.hpp>
#include <sardine/mapping/base.hpp>

#include <emu/concepts.hpp>
#include <emu/span.hpp>
#include <emu/mdspan.hpp>

namespace sardine
{
    template<typename T>
    struct view_mapper
    {
        using view_type = T;
        using source_type = T;
        using value_type = T;

        size_t offset_;

        static result< view_mapper > create(const interface::mapping_descriptor& f) {
            if (f.extents().size() > 1)
                return make_unexpected(error::view_mapper_not_scalar);
            return view_mapper{f.offset()};
        }

        static view_mapper from_view(const T&) {
            return view_mapper(0);
        }

        view_mapper(size_t offset)
            : offset_(offset)
        {}

        view_mapper(const view_mapper& other) = default;

        size_t size() const { return 1; }
        size_t offset() const { return offset_; }

        view_type& convert(span_b buffer) const {
            EMU_ASSERT_MSG(buffer.size() >= sizeof(T), "Buffer is too small to hold the value.");
            return *(reinterpret_cast<T*>(buffer.data()) + offset_);
        }

        source_type& source_convert(span_b buffer) const {
            EMU_ASSERT_MSG(buffer.size() >= sizeof(T), "Buffer is too small to hold the value.");
            return *(reinterpret_cast<T*>(buffer.data()) + offset_);
        }

        // span_b to_bytes(T& value) const {
        //     return std::as_writable_bytes(std::span{&value, 1});
        // }

        // void copy(const T& src, T& dst) const {
        //     dst = src;
        // }

        void update_url(url& u) const {
            auto params = u.params();

            params.set(offset_key, std::to_string(offset_));
            // params.set(extent_key, "[1]"); // not necessary, already default value
        }

        // static constexpr span_b as_span_of_bytes(T& value) {
        //     return std::as_writable_bytes(std::span{&value, 1});
        // }

        // static constexpr span_cb as_span_of_bytes(const T& value) {
        //     return std::as_bytes(std::span{&value, 1});
        // }
    };

    template<typename T>
    struct view_mapper< std::span<T> >
    {
        using view_type = std::span<T>;
        using source_type = std::span<T>;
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

    template<emu::cpts::mdspan MdSpan>
    struct view_mapper< MdSpan >
    {
        using view_type = MdSpan;
        using source_type = MdSpan;
        using value_type = typename MdSpan::value_type;
        using element_type = typename MdSpan::element_type;
        using mapping_type = typename MdSpan::mapping_type;

        size_t offset_;
        mapping_type mapping_;

        static result< view_mapper > create(const interface::mapping_descriptor& f) {
            return create_mapping<mapping_type>(f).map([&f](auto mapping) {
                return view_mapper(f.offset(), mapping);
            });
        }

        static view_mapper from_view(const MdSpan& mdspan) {
            return view_mapper(0, mdspan.mapping());
        }

        view_mapper(size_t offset, mapping_type mapping)
            : offset_(offset)
            , mapping_(std::move(mapping))
        {}

        view_mapper(const view_mapper& other) = default;

        size_t size() const { return mapping_.required_span_size(); }
        size_t offset() const { return offset_; }
        size_t lead_stride() const { return mapping_.stride(0); } // what about layout_f ?

        auto close_lead_dim() const {
            return submdspan_view_mapper(0);
        }

        view_type convert(span_b buffer) const {
            return view_type(reinterpret_cast<element_type*>(buffer.data()) + offset_, mapping_);
        }

        source_type source_convert(span_b buffer) const {
            return source_type(reinterpret_cast<element_type*>(buffer.data()) + offset_, mapping_);
        }

        // span_b to_bytes(MdSpan value) const {
        //     return std::as_writable_bytes(value);
        // }

        // void copy(const MdSpan& src, MdSpan& dst) const {
        //     //TODO: implement copy that works for mdspan (with strides support)
        //     std::copy_n(src.data_handle(), mapping_.required_span_size(), dst.data_handle());
        // }

        // void update_json(json::object& jo) const {

        //     jo[extent_key] = json::value_from(mapping.extents()); // or use fmt::format("[{}]", emu::extent(value, ","))

        //     if constexpr (not value.is_always_exhaustive())
        //         if (not value.is_exhaustive())
        //             jo[stride_key] = json::value_from(mapping.strides()); // or use fmt::format("[{}]", emu::stride(value, ","))
        // }

        void update_url(url& u) const {
            auto params = u.params();

            params.set(extent_key, fmt::format("[{}]", emu::extent(mapping_, ",")));
            params.set(offset_key, std::to_string(offset_));
            if constexpr (not mapping_.is_always_exhaustive())
                if (not mapping_.is_exhaustive())
                    params.set(stride_key, fmt::format("[{}]", emu::stride(mapping_, ",")));
        }

        // static constexpr span_b as_span_of_bytes(emu::cpts::mdspan auto value) {
        //     return std::as_writable_bytes(std::span{value.data_handle(), value.mapping().required_span_size()});
        // }

        // static constexpr span_cb as_span_of_bytes(emu::cpts::const_mdspan auto value) {
        //     return std::as_bytes(std::span{value.data_handle(), value.mapping().required_span_size()});
        // }

    protected:
        template<class... SliceSpecifiers>
        auto submdspan_view_mapper(SliceSpecifiers... specs) const
        {

            // Create a fake mdspan from offset and size. Use deduction guide.
            // considere the offset as a pointer to the first element of the mdspan.
            // byte is 1 byte long, so the offset is in bytes.
            emu::mdspan fake_mdspan(reinterpret_cast< byte* >(offset_), this->mapping_);


            // let mdspan do the computation to get the new submdspan.
            auto sv = emu::submdspan(fake_mdspan, specs...);

            using new_mapping_t = typename decltype(sv)::mapping_type;
            using new_mdspan_t = emu::mdspan<element_type, typename new_mapping_t::extents_type, typename new_mapping_t::layout_type>;

            // The pointer returned by data_handle is the new offset.
            return sardine::view_mapper<new_mdspan_t>{reinterpret_cast<size_t>(sv.data_handle()), sv.mapping()};
        }
    };



} // namespace sardine
