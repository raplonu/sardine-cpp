#pragma once

#include <jsoncons/json.hpp>
#include <jsoncons/pretty_print.hpp>

#include <sardine/type/managed_shm.hpp>

#include <fmt/format.h>
#include <fmt/ostream.h>

namespace sardine
{

    struct boost_sorted_policy : jsoncons::sorted_policy
    {
        template <class KeyT, class Json>
        using object = jsoncons::sorted_json_object<KeyT, Json, boost::interprocess::vector>;

        template <class Json>
        using array = jsoncons::json_array<Json, boost::interprocess::vector>;

        template <class CharT, class CharTraits, class Allocator>
        using string = boost::interprocess::basic_string<CharT, CharTraits, Allocator>;
    };

    using shm_json = jsoncons::basic_json<char, boost_sorted_policy, shm_allocator>;

    using jsoncons::json;

    struct json_handle
    {
        using shm_json::string_view_type;

        shm_json *json;
        shm_allocator alloc;


        json_handle operator[](string_view_type sv)
        {
            return {&(*json)[sv], alloc};
        }

        json_handle operator[](std::size_t i)
        {
            return {&(*json)[i], alloc};
        }
    };

} // namespace sardine

template <typename Json>
struct fmt::formatter<jsoncons::json_printable<Json>> : fmt::ostream_formatter
{
};

template <class CharT, class ImplementationPolicy, class Allocator>
struct fmt::formatter<jsoncons::basic_json<CharT, ImplementationPolicy, Allocator>>
    : fmt::formatter<jsoncons::json_printable<jsoncons::basic_json<CharT, ImplementationPolicy, Allocator>>>
{
    using json_t = jsoncons::basic_json<CharT, ImplementationPolicy, Allocator>;

    using base_t = fmt::formatter<jsoncons::json_printable<json_t>>;

    template <typename FormatContext>
    auto format(const json_t &j, FormatContext &ctx) const
    {
        return base_t::format(jsoncons::pretty_print(j), ctx);
    }
};