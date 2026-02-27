#pragma once

#include <sardine/type.hpp>
#include <sardine/type/json_fwd.hpp>
#include <sardine/type/dlpack.hpp>
#include <sardine/mapping_descriptor/interface.hpp>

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
            std::vector<size_t> extents, std::vector<size_t> strides, dlpack::data_type_ext_t data_type, size_t offset, bool is_const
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

    void tag_invoke( const json::value_from_tag&, json::value& jv, const default_mapping_descriptor & desc );

    json::result<default_mapping_descriptor> tag_invoke( const json::try_value_to_tag< default_mapping_descriptor >&, const json::value& jv);

} // namespace sardine
