#include <sardine/memory/factory.hpp>

namespace sardine::memory
{

    json::object issuer::make_manifest(const sardine::interface::mapping_descriptor& mapping) const {
        return make_manifest(mapping, mapping.required_span_size() * mapping.item_size());
    }

    json::object issuer::make_manifest(const sardine::interface::mapping_descriptor& mapping, size_t data_byte_size) const {
        return json::object{
            {scheme_key, scheme()},
            {data_key, make_data_manifest(data_byte_size)},
            {mapping_key, sardine::manifest::create_mapping_manifest(mapping)}
        };
    }

    // json::result< manifest > tag_invoke( const json::try_value_to_tag< manifest >&, const json::value& jv) {
    //     return manifest{EMU_UNWRAP( jv.try_as_object() )};
    // }

} // namespace sardine::memory