#pragma once

#include <jsoncons/json.hpp>
#include <jsoncons/pretty_print.hpp>

#include <boost/interprocess/managed_shared_memory.hpp>
#include <boost/interprocess/containers/string.hpp>
#include <boost/interprocess/containers/vector.hpp>

namespace sardine
{

namespace json
{

    struct sorted_policy
    {
        template <class KeyT, class Json>
        using object = jsoncons::sorted_json_object<KeyT, Json, boost::interprocess::vector>;

        template <class Json>
        using array = jsoncons::json_array<Json, boost::interprocess::vector>;

        template <class CharT, class CharTraits, class Allocator>
        using member_key = boost::interprocess::basic_string<CharT, CharTraits, Allocator>;
    };

    using shm_allocator = managed::v_allocator<char>;

    using allocator = std::scoped_allocator_adaptor<shm_allocator>;

    using impl_t = jsoncons::basic_json<char, sorted_policy, allocator>;

} // namespace json

    struct json_t {
        struct maybe_delete {
            void operator()(json::impl_t* impl) const {
                if (do_delete) {
                    delete impl;
                }
            }

            bool do_delete = true;
        };

        std::unique_ptr<json::impl_t, maybe_delete> impl;
        json::allocator alloc;

        json_t(json::impl_t* impl, json::allocator alloc)
            : impl(impl, maybe_delete{false})
            , alloc(alloc)
        {}

        json_t(json::impl_t impl, json::allocator alloc)
            : impl(new json::impl_t(std::move(impl)), maybe_delete{true})
            , alloc(alloc)
        {}

        json::impl_t& operator*() const { return *impl; }
        json::impl_t* operator->() const { return impl.get(); }

    };

namespace cpts
{

    template<typename T>
    concept json = emu::is_specialization<std::decay_t<T>, jsoncons::basic_json> or emu::cpts::equivalent<T, json_t>;

    template <typename T>
    concept json_parsable = requires(T value, shm::json_t json)
    {
        { json->as<T>() } -> std::same_as<T>;
        *json = jsoncons::json_type_traits<shm::json::impl_t, T>::to_json(value, json.alloc);
    };

} // namespace cpts

namespace json
{

    inline json_t empty() {
        return {jsoncons::null_type(), shm_allocator(heap_allocator)};
    }

} // namespace json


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

template <typename CharT>
struct fmt::formatter<sardine::shm::json_t, CharT> : fmt::formatter<sardine::shm::json::impl_t, CharT>
{
    using base = fmt::formatter<sardine::shm::json::impl_t, CharT>;

    template <typename FormatContext>
    auto format(const sardine::shm::json_t &j, FormatContext &ctx) const
    {
        return base::format(*j, ctx);
    }
};