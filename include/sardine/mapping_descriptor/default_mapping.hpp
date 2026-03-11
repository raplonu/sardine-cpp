#pragma once

#include <sardine/type.hpp>
#include <sardine/type/json_fwd.hpp>
#include <sardine/type/dlpack.hpp>
#include <sardine/mapping_descriptor/interface.hpp>

#include <emu/dlpack.hpp>
#include <emu/detail/mdspan_types.hpp>

#include <vector>

namespace sardine
{

    struct default_mapping_descriptor : interface::mapping_descriptor
    {
        std::vector<size_t> extents_;
        std::vector<size_t> strides_;

        // device_t device_;
        dlpack::data_type_ext_t data_type_;

        size_t offset_;
        bool is_const_;

        default_mapping_descriptor() = default;

        default_mapping_descriptor(
            std::vector<size_t> extents,
            std::vector<size_t> strides,
            dlpack::data_type_ext_t data_type,
            size_t offset, bool is_const
        );

        default_mapping_descriptor(const default_mapping_descriptor&) = default;

        default_mapping_descriptor& operator=(const default_mapping_descriptor&) = default;

        ~default_mapping_descriptor() = default;

        span<const size_t> extents() const override { return extents_; }
        bool is_strided() const override { return not strides_.empty(); }
        span<const size_t> strides() const override { return strides_; }

        // device_t device() const override { return device_; }
        dlpack::data_type_ext_t data_type() const override { return data_type_; }

        size_t offset() const override { return offset_; }
        bool is_const() const override { return is_const_; }
    };

    template<typename MdSpanType>
    default_mapping_descriptor from_mapping(const typename MdSpanType::mapping_type& mapping, size_t offset) {
        using element_type  = typename MdSpanType::element_type;
        using value_type    = typename MdSpanType::value_type;

        using extents_type  = typename MdSpanType::extents_type;
        using mapping_type  = typename MdSpanType::mapping_type;

        std::vector<size_t> extents; extents.resize(extents_type::rank());
        for (size_t i = 0; i < extents_type::rank(); ++i)
            extents[i] = mapping.extents().extent(i);

        std::vector<size_t> strides;
        if (not mapping_type::is_always_exhaustive() and not mapping.is_exhaustive()) {
            strides.resize(extents_type::rank());
            for (size_t i = 0; i < extents_type::rank(); ++i)
                strides[i] = mapping.stride(i);
        }

        return default_mapping_descriptor(
                /* extents   = */ std::move(extents),
                /* strides   = */ std::move(strides),
                /* data_type = */ emu::dlpack::data_type_ext<value_type>,
                /* offset    = */ offset,
                /* is_const  = */ emu::is_const<element_type>
        );
    }

    void tag_invoke( const json::value_from_tag&, json::value& jv, const default_mapping_descriptor & desc );

    json::result<default_mapping_descriptor> tag_invoke( const json::try_value_to_tag< default_mapping_descriptor >&, const json::value& jv);

    template<typename T>
    default_mapping_descriptor make_mapping_descriptor(
        std::vector<size_t> extents = {},
        std::vector<size_t> strides = {},
        size_t offset = 0,
        bool is_const = false
    ) {
        return default_mapping_descriptor(extents, strides, emu::dlpack::data_type_ext<T>, offset, is_const);
    }

    template<typename T>
    std::shared_ptr<interface::mapping_descriptor> make_shared_mapping_descriptor(
        std::vector<size_t> extents = {},
        std::vector<size_t> strides = {},
        size_t offset = 0,
        bool is_const = false
    ) {
        return std::make_shared<default_mapping_descriptor>(extents, strides, emu::dlpack::data_type_ext<T>, offset, is_const);
    }

} // namespace sardine
