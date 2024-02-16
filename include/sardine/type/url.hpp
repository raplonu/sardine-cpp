#pragma once

#include <sardine/type.hpp>

#include <emu/concepts.hpp>

#define BOOST_URL_NO_LIB
#include <boost/url.hpp>
#include <boost/lexical_cast.hpp>

#include <fmt/format.h>
#include <fmt/ostream.h>
#include <jsoncons/json_type_traits.hpp>
#include <jsoncons_ext/jsonpointer/jsonpointer.hpp>

namespace sardine
{

    using boost::urls::url;
    using boost::urls::url_view;

namespace urls
{
    using boost::urls::params_view;
    using boost::urls::params_ref;

    using boost::urls::parse_uri;
    using boost::urls::parse_uri_reference;

    using boost::urls::ignore_case;

} // namespace urls


    // void append_range(params_ref pr, std::string_view key, std::span<int> s) {
    //     pr.append({key, fmt::to_string(fmt::join(s, ","))});
    // }

namespace cpts
{

    template<typename T>
    concept url = emu::cpts::equivalent<T, sardine::url>
               or emu::cpts::equivalent<T, sardine::url_view>;

    template<typename T>
    concept url_params = emu::cpts::equivalent<T, sardine::urls::params_ref>
                      or emu::cpts::equivalent<T, sardine::urls::params_view>;

} // namespace cpts

} // namespace sardine

namespace jsoncons
{

    template<class Json, sardine::cpts::url Url>
    struct json_type_traits<Json, Url>
    {
        using allocator_type = typename Json::allocator_type;

        static bool is(const Json& j) noexcept {
            if (not j.template is<std::string_view>())
                return false;

            auto result = sardine::urls::parse_uri_reference(j.template as<std::string_view>());

            return result.has_value();

        }

        static Url as(const Json& j) {
            return Url(sardine::urls::parse_uri_reference(j.template as<std::string_view>()).value());
        }

        static Json to_json(const Url& val, allocator_type alloc=allocator_type()) {
            // jsoncons doesn't support boost::string_view, so we have to convert to std::string_view.
            return {std::string_view(val.buffer()), alloc};
        }
    };

    template<class Json, sardine::cpts::url_params Params>
    struct json_type_traits<Json, Params>
    {
        using allocator_type = typename Json::allocator_type;

        // We are only interested by converting to json.

        static Json to_json(const Params& params, allocator_type alloc=allocator_type()) {
            auto res = Json(jsoncons::json_object_arg, alloc);

            for (auto&& [key, value, has_value] : params) {
                if (not has_value)
                    continue; //TODO: what to do with empty params?
                jsoncons::jsonpointer::add(res, key, value, /* create_if_missing =  */ true);
            }

            return res;
        }
    };

} // namespace jsoncons

template <sardine::cpts::url Url> struct fmt::formatter<Url> : ostream_formatter {};

template<typename CharT>
struct fmt::formatter<boost::core::basic_string_view<CharT>> : fmt::formatter<fmt::basic_string_view<CharT>> {
    template <typename FormatContext>
    auto format(boost::core::basic_string_view<CharT> const &data, FormatContext &ctx) const {
        return fmt::formatter<fmt::basic_string_view<CharT>>::format({data.data(), data.size()}, ctx);
    }
};
