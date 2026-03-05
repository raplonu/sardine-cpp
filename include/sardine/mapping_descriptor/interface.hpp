#pragma once

#include <sardine/type.hpp>
#include <sardine/error.hpp>
#include <sardine/type/json_fwd.hpp>
#include <sardine/type/dlpack.hpp>

#include <emu/type_traits.hpp>

#include <array>
#include <algorithm>
#include <concepts>

namespace sardine
{

    inline constexpr auto extent_key = "extent";
    inline constexpr auto stride_key = "stride";

    inline constexpr auto data_type_key = "data_type";

    inline constexpr auto offset_key = "offset";
    inline constexpr auto is_const_key = "const";

namespace interface
{

    struct mapping_descriptor
    {
        virtual ~mapping_descriptor() = default;

        virtual span<const size_t> extents() const = 0;

        virtual bool is_strided() const { return false; }
        virtual span<const size_t> strides() const { return {}; }

        virtual dlpack::data_type_ext_t data_type() const = 0;

        virtual size_t offset() const = 0;
        virtual bool is_const() const { return false; }

        size_t item_size() const {
            auto dt = data_type();
            return dt.bits * dt.lanes / CHAR_BIT;
        }

        size_t required_span_size() const {
            return emu::required_span_size(strides(), extents());
        }

    };

    void tag_invoke( const json::value_from_tag&, json::value& jv, const mapping_descriptor & desc );

} // namespace interface

    template<typename Mapping>
    auto create_mapping(const interface::mapping_descriptor& descriptor) -> result<Mapping> {
        using Extent = typename Mapping::extents_type;
        using Layout = typename Mapping::layout_type;

        using array_t = std::array<size_t, Extent::rank()>;

        array_t extents; std::ranges::copy(descriptor.extents(), extents.begin());

        constexpr static auto rank = Mapping::extents_type::rank();

        if constexpr ( std::same_as<Layout, emu::layout_right>
                    or std::same_as<Layout, emu::layout_left> ) {

            EMU_TRUE_OR_RETURN_EC_LOG(not descriptor.is_strided(),
                errc::mapper_not_strided, "Expected non-strided mapping, but got strided.");

            return Mapping(extents);

        } else if constexpr (std::same_as<Layout, emu::layout_stride> ) {

            if (not descriptor.is_strided())
                // not having stride if fine, we can compute it.
                return Mapping(extents);
            else {
                array_t strides; std::ranges::copy(descriptor.strides(), strides.begin());

                EMU_TRUE_OR_RETURN_EC_LOG(strides.size() == rank,
                    errc::mapper_rank_mismatch, "Expected rank {}, but got {}", rank, strides.size());

                return Mapping(extents, strides);
            }

        } else // TODO: Use specialization pattern to allow custom layouts without modifying this function.
            static_assert(emu::dependent_false<Mapping>, "Layout is not supported.");
    }

namespace manifest
{

    json::object create_mapping_manifest(const interface::mapping_descriptor& md);

} // namespace manifest

} // namespace sardine
