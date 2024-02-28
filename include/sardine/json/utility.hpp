#pragma once

#include <sardine/type.hpp>
#include <sardine/type/url.hpp>
#include <sardine/json/base.hpp>
#include <sardine/json/type.hpp>

#include <emu/optional.hpp>

#include <string_view>

namespace sardine
{

namespace json
{

    template<typename T>
    concept can_handle_type = cpts::json_parsable<T>;

    constexpr auto url_scheme = "json";

    // consider to alternative where we move patch in apply_patch and steal the content.
    json_t apply_patch(json_t m, json_t patch);
    json_t apply_patch(json_t m, const jsoncons::json& patch);

namespace detail
{

    result<json_t> from_url(url_view u);

} // namespace detail

    emu::optional<url> url_of(json_t json);

    template<can_handle_type T>
    result<T> from_url(url_view u) {
        return detail::from_url(u)
            .map([](auto json) -> T {
                return json.template as<T>();
            }
        );

    }

    void update_value(json_t& json, std::string_view key_view, std::string_view value, bool has_value, bool override);

    void update_from_url_param(json_t json, urls::params_view param, bool override = false);

    json_t from_url_param(urls::params_view param);

} // namespace json


} // namespace sardine

namespace jsoncons
{
    template<class Json, class T>
    struct json_type_traits<Json, emu::optional<T>, typename std::enable_if<!is_json_type_traits_declared<emu::optional<T>>::value>::type> {
        using allocator_type = typename Json::allocator_type;

        static bool is(const Json& j) noexcept {
            return j.is_null() || j.template is<T>();
        }

        static emu::optional<T> as(const Json& j) {
            return j.is_null() ? emu::optional<T>() : emu::optional<T>(j.template as<T>());
        }

        static Json to_json(const emu::optional<T>& val, const allocator_type& alloc = allocator_type()) {
            return val.has_value() ? Json(*val, alloc) : Json::null();
        }
    };

} // namespace jsoncons
