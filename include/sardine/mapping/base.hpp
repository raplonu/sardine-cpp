#pragma once

#include <sardine/type.hpp>
#include <sardine/type/url.hpp>
#include <sardine/error.hpp>

#include <sardine/mapping/interface.hpp>

#include <array>
#include <vector>
#include <ranges>
#include <concepts>

namespace sardine
{
    constexpr auto extent_key = "extent";
    constexpr auto stride_key = "stride";
    constexpr auto offset_key = "offset";
    constexpr auto item_size_key = "item_size";

    struct default_mapping_descriptor : interface::mapping_descriptor
    {
        std::vector<size_t> extents_;
        std::vector<size_t> strides_;
        size_t offset_;
        std::size_t item_size_;

        default_mapping_descriptor(std::vector<size_t> extents, std::vector<size_t> strides, size_t offset, size_t item_size)
            : extents_(std::move(extents))
            , strides_(std::move(strides))
            , offset_(offset)
            , item_size_(item_size)
        {}

        size_t item_size() const override { return item_size_; }
        size_t offset() const override { return offset_; }
        std::span<const size_t> extents() const override { return extents_; }
        bool is_strided() const override { return not strides_.empty(); }
        std::span<const size_t> strides() const override { return strides_; }
    };

    inline result<default_mapping_descriptor> make_mapping_descriptor(urls::params_view params) {
        using vector_t = std::vector<size_t>;

        auto extents = urls::try_parse_at<vector_t>(params, extent_key).value_or(vector_t{1});

        auto strides = urls::try_parse_at<vector_t>(params, stride_key).value_or(vector_t{});

        auto offset = urls::try_parse_at<size_t>(params, offset_key).value_or(0);

        auto item_size = urls::try_parse_at<size_t>(params, item_size_key);

        EMU_TRUE_OR_RETURN_UN_EC(item_size, error::view_mapper_missing_item_size);

        return {in_place, std::move(extents), std::move(strides), offset, *item_size};
    }

    template<typename Mapping>
    auto create_mapping(const interface::mapping_descriptor& descriptor) -> result< Mapping > {
        using Extent = typename Mapping::extents_type;
        using Layout = typename Mapping::layout_type;

        using array_t = std::array<size_t, Extent::rank()>;

        array_t extents; std::ranges::copy(descriptor.extents(), extents.begin());

        constexpr static auto rank = Mapping::extents_type::rank();

        if (extents.size() != rank)
            return make_unexpected(error::view_mapper_rank_mismatch);

        if constexpr ( std::same_as<Layout, emu::layout_right>
                    or std::same_as<Layout, emu::layout_left> ) {
            return Mapping(extents);

        } else if constexpr (std::same_as<Layout, emu::layout_stride> ) {

            if (not descriptor.is_strided())
                // not having stride if fine, we can compute it.
                return Mapping(extents);
            else {
                array_t strides; std::ranges::copy(descriptor.strides(), strides.begin());

                if (strides.size() != rank)
                    return make_unexpected(error::view_mapper_rank_mismatch);

                return Mapping(extents, strides);
            }

        } else
            static_assert(emu::dependent_false<Mapping>, "Layout is not supported.");
    }

} // namespace sardine
