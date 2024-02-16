#include <sardine/shm/json.hpp>

#include <jsoncons_ext/jsonpointer/jsonpointer.hpp>

namespace sardine::shm::json
{

namespace detail
{

    json_t from_url(url_view u) {
        auto json = managed::from_url<json_t>(u);

        if (u.has_fragment())
            try {
                return json_t(&jsoncons::jsonpointer::get(*json, u.fragment()), json.alloc);
            } catch(const jsoncons::jsonpointer::jsonpointer_error&) {
                throw std::runtime_error(fmt::format("json {} at {} don't have attribute at {}", json, u.path(), u.fragment()));
            }
        else
            return json;
    }

} // namespace detail

    url url_of(const shm::json_t &json) {
        // Get the managed url and override the host.
        return managed::url_of(json).set_host("json");
    }

} // namespace sardine::shm::json
