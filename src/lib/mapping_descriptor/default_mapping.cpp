#include <sardine/mapping_descriptor/default_mapping.hpp>
#include <sardine/type/json.hpp>

namespace sardine
{
    default_mapping_descriptor::default_mapping_descriptor(
        std::vector<size_t> extents, std::vector<size_t> strides, dlpack::data_type_ext_t data_type, size_t offset, bool is_const
    ) : extents_(std::move(extents)), strides_(std::move(strides)), data_type_(data_type), offset_(offset), is_const_(is_const)
    {}


    void tag_invoke( const json::value_from_tag& tag, json::value& jv, const default_mapping_descriptor & desc )
    {
        tag_invoke(tag, jv, static_cast<const interface::mapping_descriptor&>(desc));
    }

    json::result<default_mapping_descriptor> tag_invoke( const json::try_value_to_tag< default_mapping_descriptor >&, const json::value& jv) {
        const auto& obj = EMU_UNWRAP(jv.try_as_object());

        auto data_type = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_INTERNAL(obj, data_type_key, dlpack::data_type_ext_t);
        auto extents = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_INTERNAL(obj, extent_key, std::vector<size_t>    );

        auto strides  = json::value_or(obj, stride_key  , std::vector<size_t>{} );
        auto offset   = json::value_or(obj, offset_key  , size_t{0}             );
        auto is_const = json::value_or(obj, is_const_key, false                 ); //Note: consider making this true by default.

        return default_mapping_descriptor(std::move(extents), std::move(strides), data_type, offset, is_const);
    }

} // namespace sardine
