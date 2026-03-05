#pragma once

#include <sardine/type/json_fwd.hpp>
#include <sardine/type.hpp>

#include <emu/macro.hpp>
#include <emu/functor.hpp>
#include <emu/utility.hpp>

#include <boost/json.hpp>

#include <fmt/ostream.h>

namespace sardine
{

namespace cpts
{

    template<typename T>
    concept has_json_to = boost::json::has_value_to< T >::value;

    template<typename T>
    concept has_json_from = boost::json::has_value_from< T >::value;

    template<typename T>
    concept any_json_type = std::same_as<T, json::object> || std::same_as<T, json::array> || std::same_as<T, json::string> || std::same_as<T, json::value>;

} // namespace cpts

namespace json
{

    using bj::object;
    using bj::array;
    using bj::string;

    using bj::serialize;
    using bj::parse;

    using bj::error;

    template<typename T>
    inline auto as_sardine_result(json::result<T> res) -> sardine::result<T> {
        if (res)
            return std::move(res).value();
        else
            return emu::unexpected(std::move(res).error());
    }

} // namespace json

} // namespace sardine


namespace emu::spe
{

    template<typename T, typename Error>
    struct unwrap_error< sardine::boost::system::result<T, Error> > {
        constexpr Error operator()(const sardine::boost::system::result<T, Error>& err) const {
            return err.error();
        }
    };

} // namespace emu::spe

#define SARDINE_JSON_UNWRAP(...) \
    EMU_UNWRAP( ::sardine::json::as_sardine_result(__VA_ARGS__) )

namespace sardine::json
{

namespace internal
{
    template<typename T>
    json::result<T> try_access_value_to(const object& obj, string_view key) {
        const auto& value = EMU_UNWRAP( obj.try_at(key) );

        return try_value_to<T>(value);
    }

    template<typename T>
    json::result<T> try_access_value_to(const array& arr, size_t index) {
        const auto& value = EMU_UNWRAP( arr.try_at(index) );

        return try_value_to<T>(value);
    }

    template<typename T>
    json::result<T> try_access_value_to(const value& jv, string_view key) {
        const auto& obj = EMU_UNWRAP( jv.try_as_object() );

        return try_access_value_to<T>(obj, key);
    }

    template<typename T>
    json::result<T> try_access_value_to(const value& jv, size_t index) {
        const auto& arr = EMU_UNWRAP( jv.try_as_array() );

        return try_access_value_to<T>(arr, index);
    }

} // namespace internal

    template<typename T>
    sardine::result<T> try_access_value_to(const object& obj, string_view key) {
        return as_sardine_result( internal::try_access_value_to<T>(obj, key) );
    }

    template<typename T>
    sardine::result<T> try_access_value_to(const array& arr, size_t index) {
        return as_sardine_result( internal::try_access_value_to<T>(arr, index) );
    }

    template<typename T>
    sardine::result<T> try_access_value_to(const value& jv, string_view key) {
        return as_sardine_result( internal::try_access_value_to<T>(jv, key) );
    }

    template<typename T>
    sardine::result<T> try_access_value_to(const value& jv, size_t index) {
        return as_sardine_result( internal::try_access_value_to<T>(jv, index) );
    }

    template<typename T>
    sardine::result<T> try_value_to(const value& jv) {
        return as_sardine_result( bj::try_value_to<T>(jv) );
    }

    template<typename T>
    T value_or(const object& obj, string_view key, T&& default_value) {
        auto res = try_access_value_to<T>(obj, key);

        if (res)
            return std::move(res).value();
        else
            return EMU_FWD(default_value);
    }

    template<typename T>
    T value_or(const array& arr, size_t index, T&& default_value) {
        auto res = try_access_value_to<T>(arr, index);

        if (res)
            return std::move(res).value();
        else
            return EMU_FWD(default_value);
    }

    template<typename T>
    T value_or(const value& jv, string_view key, T&& default_value) {
        auto res = try_access_value_to<T>(jv, key);

        if (res)
            return std::move(res).value();
        else
            return EMU_FWD(default_value);
    }

    template<typename T>
    T value_or(const value& jv, size_t index, T&& default_value) {
        auto res = try_access_value_to<T>(jv, index);

        if (res)
            return std::move(res).value();
        else
            return EMU_FWD(default_value);
    }

    template<typename T>
    T value_or(const value& jv, T&& default_value) {
        auto res = try_value_to<T>(jv);

        if (res)
            return std::move(res).value();
        else
            return EMU_FWD(default_value);
    }

} // namespace sardine::json

template <> struct fmt::formatter<sardine::json::value > : ostream_formatter {};
template <> struct fmt::formatter<sardine::json::object > : ostream_formatter {};
template <> struct fmt::formatter<sardine::json::array > : ostream_formatter {};
template <> struct fmt::formatter<sardine::json::string > : ostream_formatter {};

#define SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_INTERNAL(JSON_VALUE, IDX, TYPE) \
    EMU_UNWRAP( ::sardine::json::internal::try_access_value_to<TYPE>(JSON_VALUE, IDX) )

#define SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO(JSON_VALUE, IDX, TYPE) \
    EMU_UNWRAP( ::sardine::json::try_access_value_to<TYPE>(JSON_VALUE, IDX) )

#define SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_LOG(JSON_VALUE, IDX, TYPE, EC, ...) \
    EMU_UNWRAP_OR_RETURN_UN_EC_LOG( ::sardine::json::try_access_value_to<TYPE>(JSON_VALUE, IDX), EC, __VA_ARGS__ )

#define SARDINE_JSON_UNWRAP_TRY_VALUE_TO(JSON_VALUE, TYPE) \
    EMU_UNWRAP( ::sardine::json::try_value_to<TYPE>(JSON_VALUE) )

#define SARDINE_JSON_UNWRAP_TRY_VALUE_TO_OR_LOG(JSON_VALUE, TYPE, EC, ...) \
    EMU_UNWRAP_OR_RETURN_UN_EC_LOG( ::sardine::json::try_value_to<TYPE>(JSON_VALUE), EC, __VA_ARGS__ )
