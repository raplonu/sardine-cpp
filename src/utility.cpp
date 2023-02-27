#include <sardine/utility.hpp>

namespace sardine
{

    json as_json(boost::urls::params_ref params) {
        json j(jsoncons::json_object_arg, jsoncons::semantic_tag::none);
        for (auto [key, value, has_value] : params) {
            if (has_value) {
                j.insert_or_assign(key, value);
            } else {
                j.insert_or_assign(key, true);
            }
        }
        return j;
    }

} // namespace sardine
