#pragma once

#include <sardine/type/json_fwd.hpp>
#include <sardine/type.hpp>

#include <emu/macro.hpp>
#include <emu/functor.hpp>
#include <emu/utility.hpp>

#include <boost/callable_traits/return_type.hpp>
#include <boost/callable_traits/args.hpp>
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

    template<typename T>
    inline auto as_boost_json_result(emu::result<T> res) -> json::result<T> {
        if (res)
            return std::move(res).value();
        else
            return json::result<T>(boost::system::in_place_error, res.error());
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

        return bj::try_value_to<T>(value);
    }

    template<typename T>
    json::result<T> try_access_value_to(const array& arr, size_t index) {
        const auto& value = EMU_UNWRAP( arr.try_at(index) );

        return bj::try_value_to<T>(value);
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
        auto res = ::sardine::json::try_value_to<T>(jv);

        if (res)
            return std::move(res).value();
        else
            return EMU_FWD(default_value);
    }

    // template<typename Fn, typename ReturnType = emu::flat_result< boost::callable_traits::return_type_t<Fn>>>
    // auto convert_and_call(Fn &&fn, const array& arr) -> ReturnType {
    //     using args_tuple = boost::callable_traits::args_t<Fn>;
    //     constexpr auto arity = std::tuple_size_v<args_tuple>;

    //     EMU_TRUE_OR_RETURN_UN_EC(arr.size() == arity, errc::json_invalid_arity);

    //     return [&]<size_t... I>(std::index_sequence<I...>) -> ReturnType {
    //         return [&](auto&&... maybe_args) -> ReturnType {
    //             if (((maybe_args && ...)))
    //                 return std::invoke(fn, EMU_FWD(maybe_args).value()...);
    //             else
    //                 return emu::unexpected(emu::get_first_error(maybe_args...));
    //         }(try_access_value_to<emu::rm_cvref<std::tuple_element_t<I, args_tuple>>>(arr, I)...);
    //     }(std::make_index_sequence<arity>{});
    // }


    template<typename Fn, typename ConverterFn,typename... Args, typename ReturnType = emu::flat_result< boost::callable_traits::return_type_t<Fn>>>
    auto convert_and_call(Fn &&fn, ConverterFn& converter, const array& arr, Args&&... args) -> ReturnType {
        using args_tuple = boost::callable_traits::args_t<Fn>;
        constexpr auto arity = std::tuple_size_v<args_tuple>;

        EMU_TRUE_OR_RETURN_UN_EC(arr.size() + sizeof...(Args) == arity, errc::json_invalid_arity);

        return [&]<size_t... I>(std::index_sequence<I...>) -> ReturnType {
            return [&](auto&&... maybe_args) -> ReturnType {
                if (((maybe_args && ...)))
                    return std::invoke(fn, EMU_FWD(args)..., EMU_FWD(maybe_args).value()...);
                else
                    return emu::unexpected(emu::get_first_error(maybe_args...));
            }(converter.template operator()<emu::rm_cvref<std::tuple_element_t<I + sizeof...(Args), args_tuple>>>(arr[I])...);
        }(std::make_index_sequence<arity - sizeof...(Args)>{});
    }

    template<typename Fn, typename... Args, typename ReturnType = emu::flat_result< boost::callable_traits::return_type_t<Fn>>>
    auto convert_and_call(Fn &&fn, const array& arr, Args&&... args) -> ReturnType {
        auto converter = [] <typename T> (const value& jv) -> sardine::result<T> {
            return ::sardine::json::try_value_to<T>(jv);
        };

        return convert_and_call(fn, converter, arr, std::forward<Args>(args)...);

        // using args_tuple = boost::callable_traits::args_t<Fn>;
        // constexpr auto arity = std::tuple_size_v<args_tuple>;

        // EMU_TRUE_OR_RETURN_UN_EC(arr.size() + sizeof...(Args) == arity, errc::json_invalid_arity);

        // return [&]<size_t... I>(std::index_sequence<I...>) -> ReturnType {
        //     return [&](auto&&... maybe_args) -> ReturnType {
        //         if (((maybe_args && ...)))
        //             return std::invoke(fn, EMU_FWD(args)..., EMU_FWD(maybe_args).value()...);
        //         else
        //             return emu::unexpected(emu::get_first_error(maybe_args...));
        //     }(try_access_value_to<emu::rm_cvref<std::tuple_element_t<I + sizeof...(Args), args_tuple>>>(arr, I)...);
        // }(std::make_index_sequence<arity - sizeof...(Args)>{});
    }

} // namespace sardine::json

template <> struct fmt::formatter<sardine::json::value > : ostream_formatter {};
template <> struct fmt::formatter<sardine::json::object > : ostream_formatter {};
template <> struct fmt::formatter<sardine::json::array > : ostream_formatter {};
template <> struct fmt::formatter<sardine::json::string > : ostream_formatter {};

#define SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_INTERNAL(JSON_VALUE, IDX, TYPE)         \
    EMU_UNWRAP( ::sardine::json::internal::try_access_value_to<TYPE>(JSON_VALUE, IDX) )

#define SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO(JSON_VALUE, IDX, TYPE) \
    EMU_UNWRAP( ::sardine::json::try_access_value_to<TYPE>(JSON_VALUE, IDX) )

#define SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_LOG(JSON_VALUE, IDX, TYPE, EC, ...) \
    EMU_UNWRAP_OR_RETURN_UN_EC_LOG( ::sardine::json::try_access_value_to<TYPE>(JSON_VALUE, IDX), EC, __VA_ARGS__ )

#define SARDINE_JSON_UNWRAP_TRY_VALUE_TO(JSON_VALUE, TYPE) \
    EMU_UNWRAP( ::sardine::json::try_value_to<TYPE>(JSON_VALUE) )

#define SARDINE_JSON_UNWRAP_TRY_VALUE_TO_OR_LOG(JSON_VALUE, TYPE, EC, ...) \
    EMU_UNWRAP_OR_RETURN_UN_EC_LOG( ::sardine::json::try_value_to<TYPE>(JSON_VALUE), EC, __VA_ARGS__ )

namespace boost::json
{

    inline auto format_as(kind k) {
        switch (k) {
            case kind::null: return "null";
            case kind::bool_: return "bool";
            case kind::int64: return "int64";
            case kind::uint64: return "uint64";
            case kind::double_: return "double";
            case kind::string: return "string";
            case kind::array: return "array";
            case kind::object: return "object";
            default: return "unknown";
        }
    }

} // namespace boost::json