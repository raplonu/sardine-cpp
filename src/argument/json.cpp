#include <sardine/argument/json.hpp>
#include <sardine/ipc/json.hpp>

#include <jsoncons_ext/jsonpointer/jsonpointer.hpp>

namespace sardine::argument::json
{

    json_handle from_url(const url &u)
    {
        auto handle = ipc::JsonManager::instance().at(u.path());

        try {
            return {&jsoncons::jsonpointer::get(*handle.json, u.fragment()), handle.alloc};
        } catch(const jsoncons::jsonpointer::jsonpointer_error&) {
            throw std::runtime_error(fmt::format("json {} at {} don't have attribute at {}", *handle.json, u.path(), u.fragment()));
        }
    }

    emu::optional_t<url> as_url(const shm_json &json)
    {
        if (json.is<url>())
            return json.as<url>();
        else
            return emu::nullopt;
    }

} // namespace sardine::argument::json
