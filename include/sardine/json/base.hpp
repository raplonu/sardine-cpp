#pragma once

#include <sardine/json/allocator.hpp>
#include <sardine/managed/shared_memory.hpp>

#include <jsoncons/json.hpp>
#include <jsoncons/pretty_print.hpp>

#include <fmt/format.h>
#include <fmt/ostream.h>

#include <emu/type_traits.hpp>
#include <emu/concepts.hpp>
#include <emu/optional.hpp>

#include <scoped_allocator>

namespace sardine
{

namespace json
{
    constexpr auto object_arg = jsoncons::json_object_arg;
    constexpr auto array_arg = jsoncons::json_array_arg;

    using jsoncons::semantic_tag;

    struct sorted_policy
    {
        template <class KeyT, class Json>
        using object = jsoncons::sorted_json_object<KeyT, Json, boost::container::stable_vector>;

        template <class Json>
        using array = jsoncons::json_array<Json, boost::container::stable_vector>;

        template <class CharT, class CharTraits, class Allocator>
        using member_key = boost::interprocess::basic_string<CharT, CharTraits, Allocator>;
    };

    using allocator = std::scoped_allocator_adaptor<v_allocator<char>>;

    using impl_t = jsoncons::basic_json<char, sorted_policy, allocator>;

} // namespace json

    struct json_t;

namespace cpts
{

    template<typename T>
    concept base_json = emu::is_specialization<std::decay_t<T>, jsoncons::basic_json>;

    template<typename T>
    concept json = std::same_as<T, json_t> or base_json<T>;

    template<typename T>
    concept json_non_compatible = jsoncons::json_type_traits<json::impl_t, T>::is_compatible == false;

    template <typename T>
    concept json_parsable = json<T> or (not json_non_compatible<T>);

} // namespace cpts

} // namespace sardine

template <typename Json, typename CharT>
struct fmt::formatter<jsoncons::json_printable<Json>, CharT> : fmt::ostream_formatter {};

template <typename CharT, typename ImplementationPolicy, typename Allocator>
struct fmt::formatter<jsoncons::basic_json<CharT, ImplementationPolicy, Allocator>, CharT>
    : fmt::formatter<jsoncons::json_printable<jsoncons::basic_json<CharT, ImplementationPolicy, Allocator>>, CharT>
{
    using json = jsoncons::basic_json<CharT, ImplementationPolicy, Allocator>;

    using base = fmt::formatter<jsoncons::json_printable<json>>;

    template <typename FormatContext>
    auto format(const json &j, FormatContext &ctx) const
    {
        return base::format(jsoncons::pretty_print(j), ctx);
    }
};
