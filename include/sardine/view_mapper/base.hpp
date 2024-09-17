#pragma once

#include <asm-generic/errno.h>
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
        using convert_type = T&;
        using value_type = T;
        // using container_type = T;

        size_t offset_;

        static result< view_mapper > create(const interface::mapping_descriptor& f) {
            EMU_TRUE_OR_RETURN_UN_EC(f.item_size() == sizeof(value_type), error::view_mapper_item_size_mismatch);
            EMU_TRUE_OR_RETURN_UN_EC(f.extents().size() == 1             , error::view_mapper_not_scalar);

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
        // size_t lead_stride() const { return 1; }

        convert_type convert(span_b buffer) const {
            EMU_ASSERT_MSG(buffer.size() == sizeof(value_type), "Buffer size is invalid.");
            return *(reinterpret_cast<T*>(buffer.data()) + offset_);
        }

        void update_url(url& u) const {
            auto params = u.params();

            params.set(item_size_key, std::to_string(sizeof(value_type)));
            if (offset_ != 0)
                params.set(offset_key, std::to_string(offset_));
            // params.set(extent_key, "[1]"); // not necessary, already default value
        }

    };

    template<emu::cpts::any_span Span>
    struct view_mapper< Span >
    {
        using view_type = Span;
        using convert_type = Span;
        using value_type = typename Span::value_type;
        using element_type = typename Span::element_type;
        // using container_type = emu::container<value_type>;

    private:
        /**
         * @brief This fake span is used to keep track of the offset and size
         *
         * It should never be used to access the data, only to compute the subspan ibn the convert method.
         *
         */
        std::span<value_type> fake_span;

    public:
        static result< view_mapper > create(const interface::mapping_descriptor& f) {
            EMU_TRUE_OR_RETURN_UN_EC(f.item_size() == sizeof(value_type), error::view_mapper_item_size_mismatch);

            size_t size = 1;
            for (auto e : f.extents()) size *= e;

            EMU_TRUE_OR_RETURN_UN_EC(not f.is_strided(), error::view_mapper_incompatible_stride);

            return view_mapper{f.offset(), size};
        }

        static view_mapper from_view(const view_type& value) {
            return view_mapper(0, value.size());
        }

        view_mapper(size_t offset, size_t size)
            : fake_span(reinterpret_cast< value_type* >(offset), size)
        {}

        view_mapper(const view_mapper& other) = default;

        size_t size() const { return fake_span.size(); }
        size_t offset() const { return reinterpret_cast<size_t>(fake_span.data()); }
        size_t lead_stride() const { return 1; }

        convert_type convert(span_b buffer) const {
            EMU_ASSERT_MSG(buffer.size() == size() * sizeof(value_type), "Buffer size is invalid.");

            return emu::as_t<element_type>(buffer).subspan(offset(), size());
        }

        view_mapper<element_type> close_lead_dim() const {
            return {offset()};
        }

        // void copy(std::span<const T> src, std::span<T> dst) const {
        //     std::ranges::copy(src, dst.begin()); // ! doesn't work with cuda span
        // }

        void update_url(url& u) const {
            auto params = u.params();

            params.set(item_size_key, std::to_string(sizeof(value_type)));
            if (offset() != 0)
                params.set(offset_key, std::to_string(offset()));
            if (size() != 1)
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
        view_mapper subspan(size_t new_offset, size_t new_size) const {
            EMU_ASSERT_MSG(new_offset + new_size <= size(), "Subspan is out of bound.");

            // let span do the computation to get the new subspan.
            auto sv = fake_span.subspan(new_offset, new_size);

            // sv.data() is the new offset and sv.size() is the new size.
            return {reinterpret_cast<size_t>(sv.data()), sv.size()};
        }
    };

    template<emu::cpts::any_mdspan MdSpan>
    struct view_mapper< MdSpan >
    {
        using view_type = MdSpan;
        using convert_type = MdSpan;
        using element_type = typename MdSpan::element_type;

        using value_type = typename MdSpan::value_type;
        using extents_type = typename MdSpan::extents_type;
        using layout_type      = typename MdSpan::layout_type;
        using accessor_type    = typename MdSpan::accessor_type;

        using mapping_type = typename MdSpan::mapping_type;
        // using container_type = emu::mdcontainer< value_type, extents_type, layout_type, accessor_type >;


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

        convert_type convert(span_b buffer) const {
            EMU_ASSERT_MSG(buffer.size() == size() * sizeof(value_type), "Buffer size is invalid.");

            return view_type(reinterpret_cast<element_type*>(buffer.data()) + offset_, mapping_);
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

            params.set(item_size_key, std::to_string(sizeof(value_type)));


            // skip extent if rank is 0.
            if constexpr (extents_type::rank() > 0)
                // also skip if rank is 1 and extent is 1.
                if (extents_type::rank() > 1 or mapping_.extents().extent(0) > 1)
                    params.set(extent_key, fmt::format("[{}]", emu::extent(mapping_, ",")));

            if (offset_ != 0)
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
            emu::mdspan fake_mdspan(reinterpret_cast< value_type* >(offset_), this->mapping_);


            // let mdspan do the computation to get the new submdspan.
            auto sv = emu::submdspan(fake_mdspan, specs...);

            using new_mapping_t = typename decltype(sv)::mapping_type;
            using new_mdspan_t = emu::mdspan<element_type, typename new_mapping_t::extents_type, typename new_mapping_t::layout_type>;

            // The pointer returned by data_handle is the new offset.
            return sardine::view_mapper<new_mdspan_t>{reinterpret_cast<size_t>(sv.data_handle()), sv.mapping()};
        }
    };

    template<emu::cpts::any_string_view StringView>
    struct view_mapper< StringView > : view_mapper< std::span< typename StringView::value_type > >
    {
        using base_t = view_mapper< std::span<typename StringView::value_type> >;

        using view_type = StringView;
        using convert_type = StringView;
        using value_type = typename base_t::value_type;
        using element_type = typename base_t::value_type;;

        using base_t::base_t;

        view_mapper(const base_t& base) : base_t(base) {}

        static result< view_mapper > create(const interface::mapping_descriptor& f) {
            // create base_t and then construct view_mapper from it.
            return base_t::create(f).map(make<view_mapper>);
        }

        static view_mapper from_view(const view_type& value) {
            return view_mapper(0, value.size());
        }


        convert_type convert(span_b buffer) const {
            auto span_of_char = base_t::convert(buffer);

            //TODO: replace by range constructor when C++23
            return StringView(span_of_char.begin(), span_of_char.end() );
        }

    };


} // namespace sardine
