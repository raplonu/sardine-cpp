#include <sardine/buffer/factory.hpp>

namespace sardine::buffer
{
    
    json::object factory::make_manifest(const interface::mapping_descriptor& mapping) const {
        return json::object{
            {scheme_key, scheme()},
            {data_key, make_data_manifest(mapping)}//,
            // {mapping_key, sardine::manifest::create_mapping_manifest(mapping)}
        };
    }

} // namespace sardine::buffer
