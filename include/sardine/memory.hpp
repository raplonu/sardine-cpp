#pragma once

#include <sardine/context_base.hpp>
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

    // Primary template: T is a plain (not manifest-aware) type, so its manifest is a
    // single memory object. Claim the package, keep it alive in the context, and return
    // a view into it.
    template<typename T>
    struct default_claim_mapper
    {
        using result_type = result< access_type_of<T> >;

        static auto from_manifest(context_base& ctx, const json::value& manifest) -> result_type
        {
            auto [value, pkg] = EMU_UNWRAP(claim_from_manifest<T>(manifest, ctx));
            ctx.keep_alive(std::move(pkg));
            return value;
        }
    };

    /**
     * @brief Converts manifest elements into `from_manifest` parameters.
     *
     * Named struct (rather than a lambda) so the managed_request branch can
     * recurse into nested manifests by passing itself to convert_and_call.
     *
     * operator() dispatches on RequestedType to one of the claim_* helpers below;
     * each helper handles a single strategy so the branches stay readable and testable.
     */
    struct claim_converter
    {
        context_base& ctx;

        // request<T> does not own its memory: claim the owning package, hand the package
        // to the context to keep it alive, and return a non-owning view into it.
        template<typename RequestedType>
        auto claim_request(const json::value& jv) -> result<RequestedType> {
            using inner_type = typename RequestedType::access_type;
            auto claim = EMU_UNWRAP(claim_from_manifest<inner_type>(jv, ctx));
            ctx.keep_alive(std::move(claim.pkg));
            return RequestedType{ EMU_FWD(claim.value) };
        }

        // claim<T> already owns its package, so it is returned as produced.
        template<typename RequestedType>
        auto claim_claim(const json::value& jv) -> result<RequestedType> {
            return claim_from_manifest<typename RequestedType::access_type>(jv, ctx);
        }

        // managed_request_fn<F>: parse the factory args from the manifest, run the factory
        // to produce the value (recursing through *this for nested manifests), emplace it
        // in the managed segment, and keep the segment alive in the context.
        template<typename RequestedType>
        auto claim_managed_fn(const json::value& jv) -> result<RequestedType> {
            using Factory = typename RequestedType::factory_type;
            using value_t = typename RequestedType::value_type;
            auto ptr   = EMU_UNWRAP(json::try_access_value_to<memory::pointer>(jv, region::managed::ptr_key));
            auto args  = EMU_UNWRAP(json::try_access_value_to<json::array>(jv, region::managed::args_key));
            auto value = EMU_UNWRAP(json::convert_and_call(Factory{}, *this, args));
            auto [ref, region] = std::move(ptr).template open_or_create<value_t>(std::move(value));
            ctx.keep_alive(std::move(region));
            return RequestedType{ ref };
        }

        // managed_request_emplace<T, Args...>: parse Args from the manifest and construct T
        // directly in the managed segment via open_or_create.
        template<typename RequestedType>
        auto claim_managed_emplace(const json::value& jv) -> result<RequestedType> {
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
        }

        // Plain value (e.g. a bool flag): deserialize straight from the json element.
        template<typename RequestedType>
        auto claim_value(const json::value& jv) -> result<RequestedType> {
            return json::try_value_to<RequestedType>(jv);
        }

        template<typename RequestedType>
        auto operator()(const json::value& jv) -> result<RequestedType> {
            if constexpr (emu::cpts::specialization_of<RequestedType, request>) {
                return claim_request<RequestedType>(jv);
            } else if constexpr (emu::cpts::specialization_of<RequestedType, claim>) {
                return claim_claim<RequestedType>(jv);
            } else if constexpr (is_managed_request_fn_v<RequestedType>) {
                return claim_managed_fn<RequestedType>(jv);
            } else if constexpr (is_managed_request_emplace_v<RequestedType>) {
                return claim_managed_emplace<RequestedType>(jv);
            } else {
                return claim_value<RequestedType>(jv);
            }
        }
    };

    // Specialization: T exposes a static from_manifest, so its manifest is an array with
    // one element per from_manifest parameter. claim_converter turns each element into the
    // matching parameter before invoking T::from_manifest.
    template<cpts::manifest_aware T>
    struct default_claim_mapper<T>
    {
        using return_type = boost::callable_traits::return_type_t<decltype(T::from_manifest)>;

        using result_type = emu::flat_result<return_type>;

        static auto from_manifest(context_base& ctx, const json::value& manifest) -> result_type {
            claim_converter converter{ctx};
            const auto& arr = SARDINE_JSON_UNWRAP(manifest.try_as_array());
            return json::convert_and_call(T::from_manifest, converter, arr);
        }
    };

    template<typename T>
    struct claim_mapper : default_claim_mapper<T>
    {};


} // namespace spe

    struct context : context_base
    {


        template<typename T>
        auto from_manifest(const json::value& manifest) -> typename spe::claim_mapper<T>::result_type {

            using result_type = typename spe::claim_mapper<T>::result_type;

            return spe::claim_mapper<T>::from_manifest(*this, manifest);
        }

        template<typename T>
        auto from_manifest_or_throw(const json::value& manifest) -> typename spe::claim_mapper<T>::result_type::value_type {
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
