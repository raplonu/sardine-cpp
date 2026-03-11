#pragma once

#include <sardine/type.hpp>
#include <sardine/utility.hpp>
#include <sardine/error.hpp>
#include <sardine/type/json.hpp>
#include <sardine/mapping_descriptor/type_mapper.hpp>

#include <boost/callable_traits.hpp>

#include <functional>

namespace sardine
{

namespace cpts
{

    template<typename T>
    concept manifest_aware = requires(const json::array& v) {
        { T::from_manifest(v) };
    };

} // namespace cpts



// namespace detail
// {

//     template<typename T>
//     auto from_manifest(const json::object& manifest) -> result<std::pair<T, memory::s_package>>{
//         using type = emu::rm_cvref<T>;

//         constexpr auto info = make_request_info<type>();

//         auto pkg = EMU_UNWRAP( memory::manifest_to_memory_package(manifest, info) );
//         auto mapping = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO(manifest, mapping_key, default_mapping_descriptor);

//         return sardine::mapper_from_mapping< type >(mapping)
//             .map([pkg = std::move(pkg)](auto mapper) {
//                 auto bytes = pkg->bytes();
//                 return std::pair<T, memory::s_package>(std::move(mapper).convert(bytes), std::move(pkg));
//             });
//     }

// } // namespace detail

    // template<typename T>
    // auto from_manifest(const json::array& manifest) -> result<T> {
    //     return T::from_manifest(manifest);        
    // }


    template<typename T>
    auto from_manifest(const json::array& manifest) -> result<T> {
        return json::convert_and_call(T::from_manifest, manifest);
    }

    template<typename T>
    auto from_manifest_or_throw(const json::array& manifest) -> decltype(auto) {
        decltype(auto) res = EMU_UNWRAP_RES_OR_THROW(from_manifest<T>(manifest));

        return unwrap_ref(res);
    }

    template<typename T, typename Ctx>
    auto from_manifest(Ctx& ctx, const json::array& manifest) -> result<T> {
        return json::convert_and_call(T::from_manifest, manifest, ctx);
    }

    template<typename T, typename Ctx>
    auto from_manifest_or_throw(Ctx& ctx, const json::array& manifest) -> decltype(auto) {
        decltype(auto) res = EMU_UNWRAP_RES_OR_THROW(from_manifest<T>(ctx, manifest, ctx));

        return unwrap_ref(res);
    }

} // namespace sardine
