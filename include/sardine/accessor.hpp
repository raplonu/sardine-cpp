#pragma once

#include <sardine/type.hpp>
#include <sardine/type/url.hpp>

#include <sardine/accessor/base.hpp>

#include <emu/concepts.hpp>
#include <emu/span.hpp>
#include <emu/mdspan.hpp>

#include <algorithm>

namespace sardine
{

    struct md_descriptor_impl : interface::md_descriptor
    {
        std::vector<size_t> extents_;
        std::vector<size_t> strides_;
        size_t offset_;

        md_descriptor_impl(std::vector<size_t> extents, std::vector<size_t> strides, size_t offset)
            : extents_(std::move(extents))
            , strides_(std::move(strides))
            , offset_(offset)
        {}

        size_t offset() const override { return offset_; }
        std::span<const size_t> extents() const override { return extents_; }
        bool is_strided() const override { return not strides_.empty(); }
        std::span<const size_t> strides() const override { return strides_; }
    };

    // inline result<md_descriptor_impl> make_md_descriptor(url_view u) {
    //     using vector_t = std::vector<size_t>;

    //     auto params = u.params();

    //     auto extents = json::opt_to<vector_t>(json.as_object(), extent_key).value_or(vector_t{1});

    //     auto strides = json.opt<vector_t>(stride_key).value_or(vector_t{});

    //     return md_descriptor_impl(std::move(extents), std::move(strides));
    // }

    inline result<md_descriptor_impl> make_md_descriptor(urls::params_view params) {
        using vector_t = std::vector<size_t>;

        auto extents = urls::try_parse_at<vector_t>(params, extent_key).value_or(vector_t{1});

        auto strides = urls::try_parse_at<vector_t>(params, stride_key).value_or(vector_t{});

        auto offset = urls::try_parse_at<size_t>(params, offset_key).value_or(0);

        return md_descriptor_impl(std::move(extents), std::move(strides), offset);
    }

    template<typename Mapping>
    auto create_mapping(const interface::md_descriptor& f) -> result< Mapping > {
        using Extent = typename Mapping::extents_type;
        using Layout = typename Mapping::layout_type;

        using array_t = std::array<size_t, Extent::rank()>;

        array_t extents; std::ranges::copy(f.extents(), extents.begin());

        constexpr static auto rank = Mapping::extents_type::rank();

        if (extents.size() != rank)
            return make_unexpected(error::accessor_rank_mismatch);

        if constexpr ( std::same_as<Layout, emu::layout_right>
                    or std::same_as<Layout, emu::layout_left> ) {
            return Mapping(extents);

        } else if constexpr (std::same_as<Layout, emu::layout_stride> ) {

            if (not f.is_strided())
                // not having stride if fine, we can compute it.
                return Mapping(extents);
            else {
                array_t strides; std::ranges::copy(f.strides(), strides.begin());

                if (strides.size() != rank)
                    return make_unexpected(error::accessor_rank_mismatch);

                return Mapping(extents, strides);
            }

        } else
            static_assert(emu::dependent_false<Mapping>, "Layout is not supported.");
    }

    //TODO: implement submdspan for accessor

    // template<typename T>
    // auto make_accessor(const interface::md_descriptor& f) -> accessor<T> {
    //     return accessor<T>::create(f);
    // }

    // template<typename T>
    // auto make_accessor(json_t json) -> result< accessor<T> > {
    //     return make_md_descriptor(json).map([](auto md){
    //         return make_accessor<T>(md);
    //     });
    // }

    template<typename T>
    auto make_accessor(urls::params_view param) -> result< accessor<T> > {
        return make_md_descriptor(param).and_then([](auto md){
            return accessor<T>::create(md);
        });
    }

    template<typename T>
    auto accessor_from_view(T && view) -> accessor< emu::decay<T> > {
        return accessor<emu::decay<T>>::from_view(EMU_FWD(view));
    }

    // template<typename T>
    // void update_json(json::value& jv, const T& value) {
    //     accessor<T>(value).update_json(jv);
    // }

    template<typename T>
    void update_url(url& u, const T& value) {
        accessor_from_view(value).update_url(u);
    }

    // template<typename T>
    // auto as_span_of_bytes(T&& value) {
    //     return accessor<emu::decay<T>>::as_span_of_bytes(EMU_FWD(value));
    // }

    // Adds python accessor
    // template<>
    // struct accessor< py::ndarray >
    // {
    //     using array_t = py::ndarray;

    //     emu::container<size_t> shape;
    //     py::handle owner = nanobind::handle();
    //     emu::container<int64_t> strides;
    //     py::dlpack::dtype dtype;

    //     accessor(const factory& f, py::dlpack::dtype dt)
    //         : dtype(dt)
    //     {
    //         auto extents = f.extent();
    //         shape = std::view_converter(extents);
    //         if (f.is_strided())
    //             strides = std::vector<int64_t>(f.strides());
    //     }

    //     py::ndarray convert(span_b buffer) const {
    //         return py::ndarray(
    //             emu::nanobind::void_ptr(buffer.data()),
    //             shape.size(),
    //             shape.data(),
    //             owner,
    //             strides.data(), // maybe null
    //             dtype
    //         );

    //     void copy(const py::ndarray& src, py::ndarray& dst) const {
    //         py::dict d;
    //         d["src"] = src;
    //         d["dst"] = dst;

    //         // delegate the copy to numpy
    //         py::exec("dst[()] = src", /*global = */ std::move(d));

    //     }

    // };


} // namespace sardine
