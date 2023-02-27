#pragma once

#include <sardine/type/url.hpp>
#include <sardine/type/json.hpp>

namespace sardine
{

    json as_json(boost::urls::params_ref params);

    template<typename Map, typename Fn>
    auto auto_emplace(Map & map, const typename Map::key_type & key, Fn && fn) {
        if constexpr (std::is_constructible_v<typename Map::mapped_type, std::invoke_result_t<Fn>>)
            return map.emplace(key, fn());
        else
            //TODO: Adds checks to be sure that fn returns a tuple.
            return map.emplace(
                std::piecewise_construct,
                std::forward_as_tuple(key),
                fn());
    }

    template<typename Map, typename Fn>
    auto find_or_emplace(Map & map, const typename Map::key_type & key, Fn && fn)
    {
        auto it = map.find(key);
        if (it == map.end())
            it = auto_emplace(map, key, fn).first;
        return it;
    }

    template<typename Map, typename Fn>
    auto emplace_or_throw(Map & map, const typename Map::key_type & key, Fn && fn)
    {
        auto it = map.find(key);
        if (it != map.end())
            throw std::runtime_error("Key already exists");
        return auto_emplace(map, key, fn).first;
    }

} // namespace sardine
