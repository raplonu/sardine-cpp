#pragma once

#include <sardine/memory/interface.hpp>
#include <sardine/memory/package.hpp>
#include <sardine/memory/factory.hpp>
#include <sardine/memory/pointer.hpp>

#include <sardine/type/json.hpp>

namespace sardine::memory
{

namespace cpts
{

    template<typename T>
    concept manifest_aware = requires {
        &T::from_manifest;
    };

    template<typename T>
    concept not_manifest_aware = not manifest_aware<T>;

} // namespace cpts

    struct context;

namespace spe
{

    template<typename T>
    struct default_claim_mapper
    {
        using result_type = result< access_type_of<T> >;

        static auto from_manifest(context_base& ctx, const json::array& manifest) -> result_type
        {
            auto [value, pkg] = claim_from_manifest<T>(manifest);
            ctx.keep_alive(std::move(pkg));
            return value;
        }
    };

    /**
     * @brief Converts manifest elements into `from_manifest` parameters.
     *
     * Named struct (rather than a lambda) so the managed_request branch can
     * recurse into nested manifests by passing itself to convert_and_call.
     */
    struct claim_converter
    {
        context_base& ctx;

        template<typename RequestedType>
        auto operator()(const json::value& jv) -> result<RequestedType> {
            if constexpr (emu::cpts::specialization_of<RequestedType, request>) {
                using inner_type = typename RequestedType::access_type;
                auto claim = EMU_UNWRAP(claim_from_manifest<inner_type>(jv));
                ctx.keep_alive(std::move(claim.pkg));
                return RequestedType{ EMU_FWD(claim.value) };
            } else if constexpr (is_managed_request_fn_v<RequestedType>) {
                using Factory = typename RequestedType::factory_type;
                using value_t = typename RequestedType::value_type;
                auto ptr   = EMU_UNWRAP(json::try_access_value_to<memory::pointer>(jv, region::managed::ptr_key));
                auto args  = EMU_UNWRAP(json::try_access_value_to<json::array>(jv, region::managed::args_key));
                auto value = EMU_UNWRAP(json::convert_and_call(Factory{}, *this, args));
                auto [ref, region] = std::move(ptr).template open_or_create<value_t>(std::move(value));
                ctx.keep_alive(std::move(region));
                return RequestedType{ ref };
            } else if constexpr (is_managed_request_emplace_v<RequestedType>) {
                return [&]<typename... Args>(std::type_identity<std::tuple<Args...>>) -> result<RequestedType> {
                    using T = typename RequestedType::value_type;
                    auto ptr  = EMU_UNWRAP(json::try_access_value_to<memory::pointer>(jv, region::managed::ptr_key));
                    auto args = EMU_UNWRAP(json::try_access_value_to<json::array>(jv, region::managed::args_key));
                    auto factory = [&ptr](Args... a) {
                        // Forward as lvalues: open_or_create's construction may view args
                        // (e.g. std::span over a vector), which cannot bind to an rvalue.
                        return std::move(ptr).template open_or_create<T>(a...);
                    };
                    auto [ref, region] = EMU_UNWRAP(json::convert_and_call(factory, *this, args));
                    ctx.keep_alive(std::move(region));
                    return RequestedType{ ref };
                }(std::type_identity<typename RequestedType::args_tuple>{});
            } else {
                return json::try_value_to<RequestedType>(jv);
            }
        }
    };

    template<cpts::manifest_aware T>
    struct default_claim_mapper<T>
    {
        using return_type = boost::callable_traits::return_type_t<decltype(T::from_manifest)>;

        using result_type = emu::flat_result<return_type>;

        static auto from_manifest(context_base& ctx, const json::array& manifest) -> result_type {
            claim_converter converter{ctx};
            return json::convert_and_call(T::from_manifest, converter, manifest);
        }
    };

    template<typename T>
    struct claim_mapper : default_claim_mapper<T>
    {};


} // namespace spe

// namespace detail
// {

//     template<cpts::manifest_aware T>
//     auto from_manifest(const json::array& manifest) -> result< access_type_of<T> > {
//         return json::convert_and_call(T::from_manifest, manifest);
//     }

//     template<cpts::not_manifest_aware T>
//     auto from_manifest(const json::array& manifest) -> result< claim<T> > {
//         return json::convert_and_call(claim_from_manifest<T>, manifest);
//     }

// } // namespace detail


    // template<typename T>
    // auto from_manifest(const json::array& manifest) -> result<claim<T>> {
    //     return detail::from_manifest<T>(manifest);
    // }

    // template<typename T>
    // auto from_manifest_or_throw(const json::array& manifest) -> claim<T> {
    //     // Was using unwrap_ref here, but it does not forward correctly.
    //     // return unwrap_ref(EMU_UNWRAP_RES_OR_THROW(from_manifest<T>(manifest)));

    //     using return_type = decltype(from_manifest<T>(manifest));
    //     if constexpr (emu::cpts::specialization_of<typename return_type::value_type, std::reference_wrapper>) {
    //         return EMU_UNWRAP_RES_OR_THROW(from_manifest<T>(manifest)).get();
    //     } else {
    //         return EMU_UNWRAP_RES_OR_THROW(from_manifest<T>(manifest));
    //     }
    // }

    struct context : context_base
    {


        template<typename T>
        auto from_manifest(const json::array& manifest) -> typename spe::claim_mapper<T>::result_type {

            using result_type = typename spe::claim_mapper<T>::result_type;

            return spe::claim_mapper<T>::from_manifest(*this, manifest);
        }

        template<typename T>
        auto from_manifest_or_throw(const json::array& manifest) -> typename spe::claim_mapper<T>::result_type::value_type {
            // Was using unwrap_ref here, but it does not forward correctly.
            // return unwrap_ref(EMU_UNWRAP_RES_OR_THROW(from_manifest<T>(ctx, manifest)));

            using return_type = decltype(from_manifest<T>(manifest));
            if constexpr (emu::cpts::specialization_of<typename return_type::value_type, std::reference_wrapper>) {
                return EMU_UNWRAP_RES_OR_THROW(from_manifest<T>(manifest)).get();
            } else {
                return EMU_UNWRAP_RES_OR_THROW(from_manifest<T>(manifest));
            }
        }

    };

namespace spe
{


} // namespace spe



} // namespace sardine::memory
