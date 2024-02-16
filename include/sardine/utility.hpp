#pragma once

#include <sardine/type.hpp>

#include <fmt/format.h>

#include <type_traits>
#include <stdexcept>
#include <ranges>
#include <string_view>

void fun();

namespace sardine
{

    // auto split_string(std::string_view words, std::string_view delim = " ") {
    //     return std::views::split(words, delim) | std::views::transform([](auto sr) {
    //         return std::string_view(&*sr.begin(), std::ranges::distance(sr));
    //     });
    // }

namespace detail
{

    template<typename T, typename Tuple>
    struct is_constructible_from_tuple_args : std::false_type {};

    template<typename T, typename ...Args>
    struct is_constructible_from_tuple_args<T, std::tuple<Args...>> : std::is_constructible<T, Args...> {};

} // namespace detail

    template<typename T, typename ...Args>
    constexpr bool is_constructible_from_tuple_args_v = detail::is_constructible_from_tuple_args<T, Args...>::value;

    template<typename Map, typename Key, typename Fn>
    auto auto_emplace(Map & map, const Key & key, Fn && fn) {

        using result_type = std::invoke_result_t<Fn>;

        if constexpr (std::is_constructible_v<typename Map::mapped_type, result_type>)
            return map.emplace(key, fn());
        else
        {
            static_assert(
                is_constructible_from_tuple_args_v<typename Map::mapped_type, result_type>,
                "Mapped type is not constructible from the result of the function"
            );

            return map.emplace(
                std::piecewise_construct,
                std::forward_as_tuple(key),
                fn());
        }
    }

    template<typename Map, typename Key, typename Fn>
    auto find_or_emplace(Map & map, const Key & key, Fn && fn)
    {
        auto it = map.find(key);
        if (it == map.end())
            it = auto_emplace(map, key, fn).first;
        return it;
    }

    template<typename Map, typename Key, typename Fn>
    auto emplace_or_throw(Map & map, const Key & key, Fn && fn)
    {
        auto it = map.find(key);
        if (it != map.end())
            throw std::runtime_error("Key already exists");
        return auto_emplace(map, key, fn).first;
    }

} // namespace sardine

template <typename T>
struct fmt::formatter<sardine::UpdatableData<T>> {
    constexpr auto parse(format_parse_context& ctx) { return ctx.begin(); }

    template <typename FormatContext>
    auto format(sardine::UpdatableData<T> const &data, FormatContext &ctx) const {
        return fmt::format_to(ctx.out(), "{{data: {}, updated: {}}}", data.data, data.updated);
    }
};

