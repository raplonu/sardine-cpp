#pragma once

#define BOOST_URL_NO_LIB
#include <boost/url.hpp>

#include <fmt/format.h>
#include <fmt/ostream.h>
#include <jsoncons/json_type_traits.hpp>

namespace sardine
{

    using url = boost::urls::url;
    using params_ref = boost::urls::params_ref;

} // namespace sardine

template<class Json>
struct jsoncons::json_type_traits<Json, sardine::url>
{
    using allocator_type = Json::allocator_type;

    static bool is(const Json& j) noexcept
    {
        if (not j.template is<std::string>())
            return false;

        auto result = boost::urls::parse_uri(j.template as<std::string_view>());

        return result.has_value();

    }
    static sardine::url as(const Json& j)
    {
        return sardine::url(boost::urls::parse_uri(j.template as<std::string>()).value());
    }
    static Json to_json(const sardine::url& val,
                        allocator_type alloc=allocator_type())
    {
        return {fmt::to_string(val), alloc};
    }
};

template <>
struct fmt::formatter<sardine::url> : ostream_formatter {};
