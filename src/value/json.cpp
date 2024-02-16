#include <sardine/value/json.hpp>

#include <sardine/json.hpp>

#include <jsoncons_ext/mergepatch/mergepatch.hpp>

namespace sardine::json
{

    emu::optional<url> as_url(const json_t &json)
    {
        if (json.is<url>())
            return json.as<url>();
        else
            return emu::nullopt;
    }

    json_t apply_patch(json_t m, const json_t& patch)
    {
        // TODO fixes allocator management.
        // jsoncons::mergepatch::apply_merge_patch(m, patch);
        return m;
    }

} // namespace sardine::json
