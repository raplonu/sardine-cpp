#include <sardine/shm/json.hpp>
#include <sardine/shm/json/utility.hpp>

#include <sardine/type/url.hpp>

namespace sardine::shm::json
{
    shm::json_t as_json(boost::urls::params_ref params) {
        auto allocator = managed::v_allocator<char>(heap_allocator);
        shm::json_t j(shm::json::impl_t(jsoncons::json_object_arg, jsoncons::semantic_tag::none, allocator), allocator);
        for (auto [key, value, has_value] : params) {
            if (has_value) {
                j->insert_or_assign(key, value);
            } else {
                j->insert_or_assign(key, true);
            }
        }
        return j;
    }

} // namespace sardine::shm::json
