#include <sardine/mapping_descriptor/interface.hpp>

#include <sardine/type/json.hpp>

namespace sardine::interface
{

    void tag_invoke( const json::value_from_tag&, json::value& jv, const mapping_descriptor & desc )
    {
        auto& obj = jv.emplace_object();

        obj.emplace(extent_key, json::bj::value_from(desc.extents()));

        if (desc.is_strided())
            obj.emplace(stride_key, json::bj::value_from(desc.strides()));

        obj.emplace(data_type_key, json::bj::value_from(desc.data_type()));

        obj.emplace(offset_key, desc.offset());
        obj.emplace(is_const_key, desc.is_const());

    }

} // namespace sardine::interface
