#pragma once

#include <sardine/type.hpp>
#include <sardine/error.hpp>

namespace sardine
{

    constexpr auto extent_key = "extent";
    constexpr auto stride_key = "stride";
    constexpr auto offset_key = "offset";
    constexpr auto element_size_key = "element_size";

namespace interface
{

    struct md_descriptor
    {
        virtual ~md_descriptor() = default;

        virtual size_t offset() const = 0;
        virtual std::span<const size_t> extents() const = 0;
        virtual bool is_strided() const { return false; }
        virtual std::span<const size_t> strides() const { return {}; }
    };

} // namespace interface

    template<typename T>
    struct accessor
    {
        using view_type = T;
        using value_type = T;

        size_t offset_;

        static result< accessor > create(const interface::md_descriptor& f) {
            if (f.extents().size() > 1)
                return make_unexpected(error::accessor_not_scalar);
            return accessor{f.offset()};
        }

        static accessor from_view(const T&) {
            return accessor(0);
        }

        accessor(size_t offset)
            : offset_(offset)
        {}

        accessor(const accessor& other) = default;

        size_t size() const { return 1; }
        size_t offset() const { return offset_; }

        T& convert(span_b buffer) const {
            EMU_ASSERT_MSG(buffer.size() >= sizeof(T), "Buffer is too small to hold the value.");
            return *(reinterpret_cast<T*>(buffer.data()) + offset_);
        }

        // span_b to_bytes(T& value) const {
        //     return std::as_writable_bytes(std::span{&value, 1});
        // }

        void copy(const T& src, T& dst) const {
            dst = src;
        }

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
    struct accessor< std::span<T> >
    {
        using view_type = std::span<T>;
        using value_type = T;

        /**
         * @brief This fake span is used to keep track of the offset and size
         *
         * It should never be used to access the data, only to compute the subspan.
         *
         */
        std::span<std::byte> fake_span;

        static result< accessor > create(const interface::md_descriptor& f) {
            size_t size = 1;
            for (auto e : f.extents()) size *= e;

            if (f.is_strided()) {
                //TODO: check if strides are c contiguous
            }
            return accessor{f.offset(), size};
        }

        static accessor from_view(const view_type& value) {
            return accessor(0, value.size());
        }

        accessor(size_t offset, size_t size)
            : fake_span(reinterpret_cast< std::byte* >(offset), size)
        {}

        accessor(const accessor& other) = default;

        size_t size() const { return fake_span.size(); }
        size_t offset() const { return reinterpret_cast<size_t>(fake_span.data()); }
        size_t lead_stride() const { return 1; }

        view_type convert(span_b buffer) const {
            return emu::as_t<T>(buffer).subspan(offset(), size());
        }

        accessor<T> close_lead_dim() const {
            return {offset()};
        }

        void copy(std::span<const T> src, std::span<T> dst) const {
            std::ranges::copy(src, dst.begin()); // ! doesn't work with cuda span
        }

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
        accessor subspan(size_t new_offset_in_bytes, size_t new_size_in_bytes) const {

            // let span do the computation to get the new subspan.
            auto sv = fake_span.subspan(new_offset_in_bytes, new_size_in_bytes);

            // sv.data() is the new offset and sv.size() is the new size.
            return {reinterpret_cast<size_t>(sv.data()), sv.size()};
        }
    };

    template<emu::cpts::mdspan MdSpan>
    struct accessor< MdSpan >
    {
        using view_type = MdSpan;
        using value_type = typename MdSpan::value_type;
        using element_type = typename MdSpan::element_type;
        using mapping_type = typename MdSpan::mapping_type;

        size_t offset_;
        mapping_type mapping_;

        static result< accessor > create(const interface::md_descriptor& f) {
            return create_mapping<mapping_type>(f).map([&f](auto mapping) {
                return accessor(f.offset(), mapping);
            });
        }

        static accessor from_view(const MdSpan& mdspan) {
            return accessor(0, mdspan.mapping());
        }

        accessor(size_t offset, mapping_type mapping)
            : offset_(offset)
            , mapping_(std::move(mapping))
        {}

        accessor(const accessor& other) = default;

        size_t size() const { return mapping_.required_span_size(); }
        size_t offset() const { return offset_; }
        size_t lead_stride() const { return mapping_.stride(0); } // what about layout_f ?

        auto close_lead_dim() const {
            return submdspan_accessor(0);
        }

        MdSpan convert(span_b buffer) const {
            return MdSpan(reinterpret_cast<element_type*>(buffer.data()) + offset_, mapping_);
        }

        // span_b to_bytes(MdSpan value) const {
        //     return std::as_writable_bytes(value);
        // }

        void copy(const MdSpan& src, MdSpan& dst) const {
            //TODO: implement copy that works for mdspan (with strides support)
            std::copy_n(src.data_handle(), mapping_.required_span_size(), dst.data_handle());
        }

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
        auto submdspan_accessor(SliceSpecifiers... specs) const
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
            return sardine::accessor<new_mdspan_t>{reinterpret_cast<size_t>(sv.data_handle()), sv.mapping()};
        }
    };

} // namespace sardine
