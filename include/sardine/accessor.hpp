#pragma once

#include <sardine/type.hpp>
#include <sardine/json/type.hpp>
#include <sardine/type/url.hpp>

#include <emu/span.hpp>
#include <emu/mdspan.hpp>

#include <algorithm>

namespace sardine
{

    constexpr auto extent_key = "extent";
    constexpr auto stride_key = "stride";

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
        auto extents = json.opt<std::vector<std::size_t>>(extent_key).value_or(std::vector<std::size_t>{1});

        auto strides = json.opt<std::vector<std::size_t>>(stride_key);

        auto res = md_descriptor_impl(std::move(extents), std::move(strides).value_or(std::vector<std::size_t>{}));

        // if (parameters->contains("buffer"))
        //     update_with_buffer(res, parameters["buffer"]);

        return res;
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
            return emu::unexpected(fmt::format("Number of dimensions incorrect, expected {}, got {}", rank, extent_rank));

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
            return accessor{};
        }

        T& convert(span_b buffer) const {
            return emu::as_t<T>(buffer).front();
        }

        span_b to_bytes(T& value) const {
            return std::as_writable_bytes(std::span{&value, 1});
        }

        void copy(const T& src, T& dst) const {
            dst = src;
        }

        static void update_url(url& u, const T& value) {
            // auto param_ref = u.params();

            // param_ref.set(extent_key, "[1]");
        }
    };

    template<typename T>
    struct accessor< std::span<T> >
    {
        static result< accessor > create(const interface::md_descriptor& f) {
            return accessor{};
        }

        std::span<T> convert(std::span<std::byte> buffer) const {
            return emu::as_t<T>(buffer);
        }

        span_b to_bytes(std::span<T> value) const {
            return std::as_writable_bytes(value);
        }

        void copy(std::span<const T> src, std::span<T> dst) const {
            std::ranges::copy(src, dst.begin());
        }

        static void update_url(url& u, const std::span<T>& value) {
            auto param_ref = u.params();

            param_ref.set(extent_key, fmt::format("[{}]", value.size()));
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

        MdSpan convert(span_b buffer) const {
            return MdSpan(reinterpret_cast<element_type*>(buffer.data()), mapping);
        }

        span_b to_bytes(MdSpan value) const {
            return std::as_writable_bytes(value);
        }

        void copy(const MdSpan& src, MdSpan& dst) const {
            //TODO: implement copy that works for mdspan (with strides support)
            std::copy_n(src.data_handle(), src.size(), dst.data_handle());
        }

        static void update_url(url& u, const MdSpan& value) {
            auto param_ref = u.params();

            param_ref.set(extent_key, fmt::format("[{}]", emu::extent(value, ",")));

            if constexpr (not value.is_always_exhaustive())
                if (not value.is_exhaustive())
                    param_ref.set(stride_key, fmt::format("[{}]", emu::stride(value, ",")));
        }
    };

    template<typename T>
    auto make_accessor(const interface::md_descriptor& f) -> result<accessor<T>> {
        return accessor<T>::create(f);
    }

    template<typename T>
    auto make_accessor(json_t json) -> result<accessor<T>> {
        return make_md_descriptor(json).and_then([](auto md){
            return make_accessor<T>(md);
        });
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
