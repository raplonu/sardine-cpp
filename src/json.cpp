#include <sardine/json.hpp>

#include <sardine/managed.hpp>

#include <jsoncons_ext/jsonpointer/jsonpointer.hpp>

#include <emu/assert.hpp>

namespace sardine
{

    json_t json_t::parse(std::string_view s, json::allocator alloc) {
        json_t res(alloc);

        // First parse json locally. It cannot be done directly with json in shm.
        auto tmp = jsoncons::json::parse(s);
        // Then copy it to shm.
        return json::apply_patch(res, jsoncons::json::parse(s));
    }

namespace json
{

namespace detail
{

    result<json_t> from_url(url_view u) {
        return managed::from_url<json_t>(u)
            .and_then([&](json_t json) -> result<json_t> {
                if (u.has_fragment())
                    try {
                        return json_t(&jsoncons::jsonpointer::get(*json, u.fragment()), json.alloc);
                    } catch(const jsoncons::jsonpointer::jsonpointer_error&) {
                        return emu::unexpected(fmt::format("json {} at {} don't have attribute at {}", json, u.path(), u.fragment()));
                    }
                else
                    return json;
            }
        );
    }

    // Stollen implementation from jsoncons_ext/mergepatch/mergepatch.hpp
    // with a fix for allocator management.
    template <class Json>
    Json& apply_merge_patch(Json& target, const Json& patch, typename Json::allocator_type allocator)
    {
        using namespace jsoncons;

        switch (patch.type())
        {
            case json_type::object_value:
            {
                if (!target.is_object())
                {
                    target = Json(json_object_arg, allocator);
                }
                for (auto& member : patch.object_range())
                {
                    auto it = target.find(member.key());
                    if (it != target.object_range().end())
                    {
                        Json& item = it->value();
                        target.erase(it);
                        if (!member.value().is_null())
                        {
                            target.try_emplace(member.key(), apply_merge_patch(item, member.value(), allocator));
                        }
                    }
                    else if (!member.value().is_null())
                    {
                        Json item(json_object_arg, allocator);
                        target.try_emplace(member.key(), apply_merge_patch(item, member.value(), allocator));

                    }
                }
                return target;
            }
            case json_type::array_value:
            {
                 if (!target.is_array())
                {
                    target = Json(json_array_arg, allocator);
                }
                for (std::size_t idx{}; idx < patch.size(); ++idx)
                {
                    if (idx < target.size())
                    {
                        Json item = target[idx];
                        target[idx] = apply_merge_patch(item, patch[idx], allocator);
                    }
                    else
                    {
                        Json item(json_object_arg, allocator);
                        target.emplace_back(apply_merge_patch(item, patch[idx], allocator));
                    }
                }
                return target;
            }
            default:
                return target = patch;
        }

    }

    template <class JsonTarget, class JsonPatch>
    JsonTarget apply_merge_patch(JsonTarget& target, const JsonPatch& patch, typename JsonTarget::allocator_type allocator = typename JsonTarget::allocator_type())
    {
        using namespace jsoncons;

        switch (patch.type())
        {
            case json_type::object_value:
            {
                if (!target.is_object())
                {
                    target = JsonTarget(json_object_arg, allocator);
                }
                for (auto& member : patch.object_range())
                {
                    auto it = target.find(member.key());
                    if (it != target.object_range().end())
                    {
                        JsonTarget& item = it->value();
                        target.erase(it);
                        if (!member.value().is_null())
                        {
                            target.try_emplace(member.key(), apply_merge_patch(item, member.value(), allocator));
                        }
                    }
                    else if (!member.value().is_null())
                    {
                        JsonTarget item(json_object_arg, allocator);
                        target.try_emplace(member.key(), apply_merge_patch(item, member.value(), allocator));

                    }
                }
                return target;
            }
            case json_type::array_value:
            {
                 if (!target.is_array())
                {
                    target = JsonTarget(json_array_arg, allocator);
                }
                for (std::size_t idx{}; idx < patch.size(); ++idx)
                {
                    if (idx < target.size())
                    {
                        JsonTarget item = target[idx];
                        target[idx] = apply_merge_patch(item, patch[idx], allocator);
                    }
                    else
                    {
                        JsonTarget item(json_object_arg, allocator);
                        target.emplace_back(apply_merge_patch(item, patch[idx], allocator));
                    }
                }
                return target;
            }
            case json_type::null_value:
            {
                target = JsonTarget::null();
                return target;
            }
            case json_type::bool_value:
            {
                target = patch.as_bool();
                return target;
            }
            case json_type::int64_value:
            {
                target = patch.template as<int64_t>();
                return target;
            }
            case json_type::uint64_value:
            {
                target = patch.template as<uint64_t>();
                return target;
            }
            case json_type::half_value: //TODO: check if casting half as double is ok
            // {
            //     target = patch.template as<half_arg_t>();
            //     return target;
            // }
            case json_type::double_value:
            {
                target = patch.as_double();
                return target;
            }
            case json_type::string_value:
            {
                target = JsonTarget(patch.as_string_view(), allocator);
                return target;
            }
            case json_type::byte_string_value:
            {
                target = JsonTarget(patch.as_byte_string_view(), allocator);
                return target;
            }
            default:
                EMU_UNREACHABLE;
        }

    }

} // namespace detail

    emu::optional<url> url_of(json_t json) {
        // Get the managed url and override the host.
        return managed::url_of(json).map([](url u){ return u.set_scheme(url_scheme); });
    }

    emu::optional<url> as_url(json_t json) {
        if (json.is<url>())
            return json.as<url>();
        else
            return emu::nullopt;
    }

    json_t apply_patch(json_t m, json_t patch) {
        *m = detail::apply_merge_patch(*m, *patch, m.alloc);
        return m;
    }

    json_t apply_patch(json_t m, const jsoncons::json& patch) {
        *m = detail::apply_merge_patch(*m, patch, m.alloc);
        return m;
    }

    void update_value(json_t& json, std::string_view key_view, std::string_view value, bool has_value, bool override) {
        if (key_view.empty())
            return;

        auto key = key_view.starts_with("/") ? std::string(key_view) : fmt::format("/{}", key_view);

        namespace jpointer = jsoncons::jsonpointer;

        if (not override and jpointer::contains(*json, key))
            return;

        auto dest = has_value ? json_t::parse(value, json.alloc) : json_t::null();

        //TODO: check if json will take the ownership of dest !!
        jpointer::replace(*json, key, *dest, /* create_if_missing =  */ true);
    }

    void update_from_url_param(json_t json, urls::params_view param, bool override) {
        for (auto&& [key, value, has_value] : param) {
            update_value(json, key, value, has_value, override);
        }
    }

    json_t from_url_param(urls::params_view param) {
        json_t j;
        update_from_url_param(j, param);
        return j;
    }

} // namespace json

} // namespace sardine
