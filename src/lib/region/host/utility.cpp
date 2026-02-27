#include  <sardine/region/host/utility.hpp>
#include <sardine/type/json.hpp>

namespace sardine::region::host
{


    void tag_invoke( const json::value_from_tag&, json::value& jv, const ressource_kind& r_kind) {
        jv = format_as(r_kind);
    }

    json::result< ressource_kind > tag_invoke( const json::try_value_to_tag< ressource_kind >&, const json::value& jv ) {
        const auto& str = EMU_UNWRAP(jv.try_as_string());

        return EMU_UNWRAP_OR_RETURN_ERROR(ressource_kind_from(str));
    }

} // namespace sardine::region::host
