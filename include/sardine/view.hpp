#pragma once

#include <sardine/type.hpp>
#include <sardine/json/type.hpp>
#include <sardine/type/url.hpp>
#include <sardine/utility.hpp>

#include <emu/span.hpp>
#include <emu/mdspan.hpp>
#include <emu/utility.hpp>

namespace sardine
{

    // constexpr auto extent_key = "extent";
    // constexpr auto stride_key = "stride";

namespace detail
{

    // template<std::size_t N>
    // auto to_array(std::string_view sv, std::string_view delim = ",") -> result<std::array<std::size_t, N> > {
    //     std::array<std::size_t, N> res;
    //     auto it = res.begin();

    //     for (auto ss = emu::split_string(sv, delim)) {
    //         std::size_t result;

    //         if(not boost::try_lexical_convert::try_lexical_convert(ss, result))
    //             return emu::unexpected(fmt::format("Parameter {} contains an invalid value: {}.", sv, ss));

    //         *it++ = result;
    //     }

    //     if (it != res.end())
    //         return emu::unexpected(fmt::format("Parameter is missing {} values.", std::distance(it, res.end())));

    //     return res;
    // }

} // namespace detail

    template<emu::cpts::mdspan MdSpan>
    void update_url(url& u, MdSpan ms) {
        auto param_ref = u.params();

        param_ref.set(extent_key, fmt::format("[{}]", emu::extent(ms, ",")));

        if constexpr (not ms.is_always_exhaustive())
            if (not ms.is_exhaustive())
                param_ref.set(stride_key, fmt::format("[{}]", emu::stride(ms, ",")));
    }

    template<typename Mapping>
    auto create_mapping(json_t json) -> result<Mapping> {
        using Extent = typename Mapping::extents_type;
        using Layout = typename Mapping::layout_type;

        using array_t = std::array<std::size_t, Extent::rank()>;

        auto extents = json.opt<array_t>(extent_key);
        if (not extents)
            return emu::unexpected(fmt::format("{} parameter is missing", extent_key));

        if constexpr ( std::same_as<Layout, emu::layout_right>
                    or std::same_as<Layout, emu::layout_left> ) {

            return Mapping(*extents);

        } else if constexpr (std::same_as<Layout, emu::layout_stride> ) {

            if (auto strides = json.opt<array_t>(stride_key); not strides)
                // not having stride if fine, we can compute it.
                return Mapping(*extents);
            else
                return Mapping(*extents, *strides);

        } else
            static_assert(false, "Layout is not supported.");
    }

    template<typename T>
    struct view_converter {
        using element_type = T;

        view_converter() = default;

        T& convert(span_b s) const {
            EMU_ASSERT_MSG(s.size() >= sizeof(T),
                "The memory array is too small to hold a value.");

            return *reinterpret_cast<T*>(s.data());
        }

        static result<view_converter> create(json_t json) {
            return view_converter();
        }
    };

    template<emu::cpts::span Span>
    struct view_converter< Span > {
        using element_type = typename Span::element_type;

        view_converter() = default;

        auto convert(span_b s) const {
            EMU_ASSERT_MSG(s.size() % sizeof(element_type) == 0,
                "The memory array is not a multiple of the element type size.");

            return emu::as_t<element_type>(s);
        }

        Span convert_buffer(std::span<element_type> s) const {
            return s;
        }

        static result<view_converter> create(json_t json) {
            return view_converter();
        }
    };

    template<emu::cpts::mdspan MdSpan>
    struct view_converter< MdSpan > {
        using element_type = typename MdSpan::element_type;
        using mapping_type = typename MdSpan::mapping_type;

        mapping_type mapping;

        view_converter(mapping_type mapping)
            : mapping(mapping)
        {}

        MdSpan convert(span_b s) const {
            EMU_ASSERT_MSG(s.size() >= mapping.required_span_size() * sizeof(element_type),
                "The memory array is too small to hold a mdspan.");

            return MdSpan(reinterpret_cast<element_type*>(s.data()), mapping);
        }

        MdSpan convert_buffer(std::span<element_type> s) const {
            return MdSpan(s.data(), mapping.extents());
        }

        static result<view_converter> create(json_t json) {
            return create_mapping<mapping_type>(json).map([](auto mapping) {
                // // check that the span is large enough.
                // std::size_t required_span_size = mapping.required_span_size();
                // if (required_span_size * sizeof(element_type) > s.size())
                //     return emu::unexpected(fmt::format(
                //         "The memory array is too small to hold a mdspan with shape {} and area of {}, size is {}.",
                //         emu::extent(mapping), required_span_size * sizeof(element_type),
                //         s.size()
                //     ));

                return view_converter(mapping);
            });
        }
    };

    // template<typename T>
    // auto accessor(jsont_t json) {
    //     if      constexpr (emu::cpts::mdspan<T>) return as_mdspan<T>::create(json);
    //     else if constexpr (emu::cpts::span<T>  ) return   as_span<T>::create(json);
    //     else                                     return      as_t<T>::create(json);
    // }



    template<typename T>
    using result_type = result<std::conditional_t<emu::is_ref<T>, std::reference_wrapper<emu::rm_ref<T>>, T>>;

    template<typename T>
    auto convert_view(span_b s, json_t json) -> result_type<T> {
        return view_converter<T>::create(json).map([&](auto as){ return as.convert(s); });
    }

} // namespace sardine
