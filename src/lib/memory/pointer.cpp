#include  <sardine/memory/pointer.hpp>
#include  <sardine/type/json.hpp>

namespace sardine::memory
{

    json::result< pointer > tag_invoke( const json::try_value_to_tag< pointer >&, const json::value& jv) {
        auto scheme = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_INTERNAL( jv, scheme_key, std::string);

        if (scheme == region::managed::manifest_scheme) {
            return pointer{EMU_UNWRAP(json::bj::try_value_to<region::managed::pointer>(jv))};
        } else if (scheme == cache::manifest_scheme) {
            return pointer{EMU_UNWRAP(json::bj::try_value_to<cache::pointer>(jv))};
        } else {
            EMU_RETURN_EC(errc::manifest_invalid_scheme);
        }
    }

} // namespace sardine::memory