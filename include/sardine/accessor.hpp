#pragma once

#include <sardine/type.hpp>
#include <sardine/json/utility.hpp>
#include <sardine/type/url.hpp>

#include <emu/span.hpp>
#include <emu/mdspan.hpp>

#include <algorithm>

namespace sardine
{

    constexpr auto extent_key = "extent";
    constexpr auto stride_key = "stride";
    // constexpr auto elem_size_key = "elem_size";

// namespace detail {

//     template<typename T>
//     constexpr std::size_t element_size_of() {
//         if constexpr (emu::cpts::view<T>)
//             return sizeof(typename T::element_type);
//         else
//             return sizeof(T);
//     }

// } // namespace detail

//     template<typename T>
//     constexpr std::size_t element_size_of = detail::element_size_of<T>();

    // Handle reference, span and mdspan
    // converts a value to a span of bytes
    template<typename View>
    constexpr span_cb as_span(const View& value) {
        if constexpr (emu::cpts::span<View>)
            return std::as_bytes(value);
        if constexpr (emu::cpts::mdspan<View>)
            return std::as_bytes(std::span{value.data_handle(), value.mapping().required_span_size()});
        else
            return std::as_bytes(std::span{&value, 1});
    }

namespace interface
{

    struct md_descriptor
    {
        virtual ~md_descriptor() = default;

        virtual std::span<const std::size_t> extents() const = 0;
        virtual bool is_strided() const { return false; }
        virtual std::span<const std::size_t> strides() const { return {}; }
    };

} // namespace interface

    struct md_descriptor_impl : interface::md_descriptor
    {
        std::vector<std::size_t> extents_;
        std::vector<std::size_t> strides_;

        md_descriptor_impl(std::vector<std::size_t> extents, std::vector<std::size_t> strides)
            : extents_(std::move(extents))
            , strides_(std::move(strides))
        {}

        std::span<const std::size_t> extents() const override { return extents_; }
        bool is_strided() const override { return not strides_.empty(); }
        std::span<const std::size_t> strides() const override { return strides_; }
    };

    inline result<md_descriptor_impl> make_md_descriptor(json_t json) {
        using vector_t = std::vector<std::size_t>;

        auto extents = json.opt<vector_t>(extent_key).value_or(vector_t{1});

        auto strides = json.opt<vector_t>(stride_key).value_or(vector_t{});

        return md_descriptor_impl(std::move(extents), std::move(strides));
    }

    template<typename Mapping>
    auto create_mapping(const interface::md_descriptor& f) -> result<Mapping> {
        using Extent = typename Mapping::extents_type;
        using Layout = typename Mapping::layout_type;

        using array_t = std::array<std::size_t, Extent::rank()>;

        array_t extents; std::ranges::copy(f.extents(), extents.begin());

        constexpr static auto rank = Mapping::extents_type::rank();
        const auto extent_rank = extents.size();

        if (extent_rank != rank)
            return unexpected(fmt::format("Number of dimensions incorrect, expected {}, got {}", rank, extent_rank));

        if constexpr ( std::same_as<Layout, emu::layout_right>
                    or std::same_as<Layout, emu::layout_left> ) {
            return Mapping(extents);

        } else if constexpr (std::same_as<Layout, emu::layout_stride> ) {

            if (not f.is_strided())
                // not having stride if fine, we can compute it.
                return Mapping(extents);
            else {
                array_t strides; std::ranges::copy(f.strides(), strides.begin());
                return Mapping(extents, strides);
            }

        } else
            static_assert(false, "Layout is not supported.");
    }

    template<typename T>
    struct accessor
    {
        static result< accessor > create(const interface::md_descriptor& f) {
            if (f.extents().size() != 0)
                return unexpected("Expected 0 dimension");
            return accessor{};
        }

        static accessor create(const T& value) {
            return accessor{};
        }

        accessor(T& view) {}

        T& convert(span_b buffer) const {
            return emu::as_t<T>(buffer).front();
        }

        // span_b to_bytes(T& value) const {
        //     return std::as_writable_bytes(std::span{&value, 1});
        // }

        // void copy(const T& src, T& dst) const {
        //     dst = src;
        // }

        static void update_url(url& u, const T& value) {
            auto param_ref = u.params();

            param_ref.set(extent_key, "[1]");
            // param_ref.set(elem_size_key, fmt::to_string(element_size_of<T>));
        }
    };

    template<typename T>
    struct accessor< std::span<T> >
    {
        std::size_t size;

        static result< accessor > create(const interface::md_descriptor& f) {
            if (f.extents().size() != 1)
                return unexpected("Expected 1 dimension");
            return accessor{f.extents().front()};
        }

        static accessor create(const std::span<T>& value) {
            return accessor{};
        }

        accessor(std::span<T>& view)
            : size(view.size())
        {}

        std::span<T> convert(std::span<std::byte> buffer) const {
            return emu::as_t<T>(buffer);
        }

        // span_b to_bytes(std::span<T> value) const {
        //     return std::as_writable_bytes(value);
        // }

        // void copy(std::span<const T> src, std::span<T> dst) const {
        //     std::ranges::copy(src, dst.begin());
        // }

        static void update_url(url& u, const std::span<T>& value) {
            auto param_ref = u.params();

            param_ref.set(extent_key, fmt::format("[{}]", value.size()));
            // param_ref.set(elem_size_key, fmt::to_string(element_size_of<T>));
        }
    };

    template<emu::cpts::mdspan MdSpan>
    struct accessor< MdSpan >
    {
        using element_type = typename MdSpan::element_type;
        using mapping_type = typename MdSpan::mapping_type;

        mapping_type mapping;

        static result< accessor > create(const interface::md_descriptor& f) {
            return create_mapping<mapping_type>(f).map([](auto mapping){
                return accessor{mapping};
            });
        }

        accessor(const MdSpan& mdspan)
            : mapping(mdspan.mapping())
        {}

        MdSpan convert(span_b buffer) const {
            return MdSpan(reinterpret_cast<element_type*>(buffer.data()), mapping);
        }

        // span_b to_bytes(MdSpan value) const {
        //     return std::as_writable_bytes(value);
        // }

        // void copy(const MdSpan& src, MdSpan& dst) const {
        //     //TODO: implement copy that works for mdspan (with strides support)
        //     std::copy_n(src.data_handle(), src.size(), dst.data_handle());
        // }

        static void update_url(url& u, const MdSpan& value) {
            auto param_ref = u.params();

            param_ref.set(extent_key, fmt::format("[{}]", emu::extent(value, ",")));
            // param_ref.set(elem_size_key, fmt::to_string(element_size_of<element_type>));

            if constexpr (not value.is_always_exhaustive())
                if (not value.is_exhaustive())
                    param_ref.set(stride_key, fmt::format("[{}]", emu::stride(value, ",")));
        }
    };

    template<typename T>
    auto make_accessor(const interface::md_descriptor& f) -> accessor<T> {
        return accessor<T>::create(f);
    }

    template<typename T>
    auto make_accessor(json_t json) -> result< accessor<T> > {
        return make_md_descriptor(json).map([](auto md){
            return make_accessor<T>(md);
        });
    }

    template<typename T>
    auto make_accessor(urls::params_view param) -> result< accessor<T> > {
        auto j = json::from_url_param(param);

        return make_accessor<T>(j);
    }

    template<typename T>
    void update_url(url& u, const T& value) {
        accessor<T>::update_url(u, value);
    }

    // Adds python accessor
    // template<>
    // struct accessor< nb::ndarray >
    // {
    //     using array_t = nb::ndarray;

    //     emu::container<size_t> shape;
    //     nb::handle owner = nanobind::handle();
    //     emu::container<int64_t> strides;
    //     nb::dlpack::dtype dtype;

    //     accessor(const factory& f, nb::dlpack::dtype dt)
    //         : dtype(dt)
    //     {
    //         auto extents = f.extent();
    //         shape = std::view_converter(extents);
    //         if (f.is_strided())
    //             strides = std::vector<int64_t>(f.strides());
    //     }

    //     nb::ndarray convert(span_b buffer) const {
    //         return nb::ndarray(
    //             emu::nanobind::void_ptr(buffer.data()),
    //             shape.size(),
    //             shape.data(),
    //             owner,
    //             strides.data(), // maybe null
    //             dtype
    //         );

    //     void copy(const nb::ndarray& src, nb::ndarray& dst) const {
    //         nb::dict d;
    //         d["src"] = src;
    //         d["dst"] = dst;

    //         // delegate the copy to numpy
    //         nb::exec("dst[()] = src", /*global = */ std::move(d));

    //     }

    // };


} // namespace sardine
