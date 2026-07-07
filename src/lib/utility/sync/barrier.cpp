#include <sardine/utility/sync/barrier.hpp>
#include <sardine/type/json.hpp>

#include <emu/string.hpp>

namespace sardine::sync
{


    void tag_invoke( const json::value_from_tag&, json::value& jv, const WaiterConfig& wc) {
        auto& obj = jv.emplace_object();

        obj.emplace("sleep", wc.sleep);
        obj.emplace("offset", wc.offset);
    }

    json::result< WaiterConfig > tag_invoke( const json::try_value_to_tag< WaiterConfig >&, const json::value& jv) {
        const auto& obj = EMU_UNWRAP(json::bj::try_value_to<json::object>(jv));

        auto sleep = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_INTERNAL(obj, "sleep", bool);

        
        auto offset = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_INTERNAL(obj, "offset", std::ptrdiff_t);

        return WaiterConfig{.sleep = sleep, .offset = offset};
    }

    void tag_invoke( const json::value_from_tag&, json::value& jv, const NotifierConfig& nc) {
        tag_invoke(json::value_from_tag{}, jv, static_cast<const WaiterConfig&>(nc));
        
        auto& obj = jv.as_object(); // jv is now an object because of the previous tag_invoke.
        obj.emplace("and_wait", nc.and_wait);
    }
    
    json::result< NotifierConfig > tag_invoke( const json::try_value_to_tag< NotifierConfig >&, const json::value& jv) {
        auto waiter_config = EMU_UNWRAP( tag_invoke(json::try_value_to_tag<WaiterConfig>{}, jv) );

        const auto& obj = EMU_UNWRAP(json::bj::try_value_to<json::object>(jv));

        auto and_wait = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_INTERNAL(obj, "and_wait", bool);

        return NotifierConfig{waiter_config.sleep, waiter_config.offset, and_wait};
    }

} // namespace sardine::sync
