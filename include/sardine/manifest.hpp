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

// namespace cpts
// {

//     template<typename T>
//     concept needs_context = std::tuple_size_v<boost::callable_traits::args_t<decltype(T::from_manifest)>> > 1;

// } // namespace cpts

//     template<typename T>
//     using context_type = std::tuple_element_t<0, boost::callable_traits::args_t<decltype(T::from_manifest)>>;

//     template<typename T, typename Ctx>
//     auto from_manifest(Ctx& ctx, const json::array& manifest) -> result<T> {
//         return json::convert_and_call(T::from_manifest, manifest, ctx);
//     }

//     template<typename T, typename Ctx>
//     auto from_manifest_or_throw(Ctx& ctx, const json::array& manifest) -> decltype(auto) {
//         // Was using unwrap_ref here, but it does not forward correctly.
//         // return unwrap_ref(EMU_UNWRAP_RES_OR_THROW(from_manifest<T>(ctx, manifest)));

//         using return_type = decltype(from_manifest<T>(ctx, manifest));
//         if constexpr (emu::cpts::specialization_of<typename return_type::value_type, std::reference_wrapper>) {
//             return EMU_UNWRAP_RES_OR_THROW(from_manifest<T>(ctx, manifest)).get();
//         } else {
//             return EMU_UNWRAP_RES_OR_THROW(from_manifest<T>(ctx, manifest));
//         }
//     }

} // namespace sardine
