#pragma once

#include <sardine/fwd.hpp>
#include <sardine/region/managed.hpp>
#include <sardine/region/cache.hpp>
#include <sardine/type/json_fwd.hpp>

#include <boost/callable_traits/return_type.hpp>

#include <tuple>
#include <variant>

namespace sardine
{

namespace memory
{

    struct pointer
    {
        std::variant<region::managed::pointer, cache::pointer> ptr;


        template<typename T, typename... Args>
        auto open_or_create(Args&&... args) & -> std::pair<region::managed::return_type<T>, region::managed_t> {
            return std::visit([&] (auto& specific_ptr) {
                return specific_ptr.template open_or_create<T>(EMU_FWD(args)...);
            }, ptr);
        }

        // TODO: check if move overload is justified. It's probably not.
        template<typename T, typename... Args>
        auto open_or_create(Args&&... args) && -> std::pair<region::managed::return_type<T>, region::managed_t> {
            return std::visit([&] (auto&& specific_ptr) {
                return std::move(specific_ptr).template open_or_create<T>(EMU_FWD(args)...);
            }, std::move(ptr));
        }

    };

    json::result< pointer > tag_invoke( const json::try_value_to_tag< pointer >&, const json::value& jv);

    /**
     * @brief A reference to a value living in a managed region, built from a factory.
     *
     * Strategy 2: resolved from a pointer manifest object { ptr, args }. The framework
     * parses `args` into Factory's parameters, calls `Factory{}(...)` to produce a
     * value, and emplaces that value into the segment via open_or_create. `value`
     * refers to the in-shm object; the context keeps the segment alive.
     *
     * `Factory` must be default-constructible (e.g. a captureless lambda); request as
     * `managed_request_fn<decltype(make_toto)>`.
     */
    template<typename Factory>
    struct managed_request_fn
    {
        using factory_type = Factory;
        using value_type   = boost::callable_traits::return_type_t<Factory>;
        using args_tuple    = boost::callable_traits::args_t<Factory>;

        region::managed::return_type<value_type> value;
    };

    /**
     * @brief A reference to a value living in a managed region, emplaced in-place.
     *
     * Strategy 3: resolved from a pointer manifest object { ptr, args }. The framework
     * parses `args` into `Args...` and calls open_or_create<T>(args...) to construct T
     * directly in the segment. `value` refers to the in-shm object; the context keeps
     * the segment alive.
     */
    template<typename T, typename... Args>
    struct managed_request_emplace
    {
        using value_type = T;
        using args_tuple = std::tuple<Args...>;

        region::managed::return_type<T> value;
    };

    template<typename>   inline constexpr bool is_managed_request_fn_v = false;
    template<typename F> inline constexpr bool is_managed_request_fn_v<managed_request_fn<F>> = true;

    template<typename>                  inline constexpr bool is_managed_request_emplace_v = false;
    template<typename T, typename... A> inline constexpr bool is_managed_request_emplace_v<managed_request_emplace<T, A...>> = true;

} // namespace memory

namespace cpts
{

    template<typename T>
    concept managed_request_fn = memory::is_managed_request_fn_v<T>;

    template<typename T>
    concept managed_request_emplace = memory::is_managed_request_emplace_v<T>;

    template<typename T>
    concept managed_request = managed_request_fn<T> or managed_request_emplace<T>;

} // namespace cpts

namespace spe
{

    //TODO: implement default_manifest_maker<RequestFn> that enforces the
    // correct arguments for the factory or emplace constructor.

    template<cpts::managed_request RequestFn>
    struct default_manifest_reader<RequestFn>
    {
        using value_type = typename RequestFn::value_type;
        using args_tuple = typename RequestFn::args_tuple;

        // Recursively the most derived of the arguments' minimal contexts.
        using minimal_context_type = typename detail::from_manifest_minimal_context<args_tuple>::type;

        template<cpts::context Ctx>
            requires cpts::managed_request_fn<RequestFn>
        static auto from_manifest(Ctx& ctx, const json::value& jv) -> result<RequestFn> {
            using factory_type = typename RequestFn::factory_type;

            const auto manifest = SARDINE_JSON_UNWRAP(jv.try_as_object());

            auto ptr   = EMU_UNWRAP(json::try_access_value_to<memory::pointer>(manifest, region::managed::ptr_key));
            auto args  = EMU_UNWRAP(json::try_access_value_to<json::array>(manifest, region::managed::args_key));

            auto value = EMU_UNWRAP(json::convert_and_call(factory_type{}, detail::converter{ctx}, args));
            auto [ref, region] = std::move(ptr).template open_or_create<value_type>(std::move(value));

            ctx.keep_alive(std::move(region));

            return RequestFn{ ref };
        }

        template<cpts::context Ctx>
            requires cpts::managed_request_emplace<RequestFn>
        static auto from_manifest(Ctx& ctx, const json::value& jv) -> result<RequestFn> {
            return [&]<typename... Args>(std::type_identity<std::tuple<Args...>>) -> result<RequestFn> {
                using T = typename RequestFn::value_type;

                const auto manifest = SARDINE_JSON_UNWRAP(jv.try_as_object());

                auto ptr  = EMU_UNWRAP(json::try_access_value_to<memory::pointer>(manifest, region::managed::ptr_key));
                auto args = EMU_UNWRAP(json::try_access_value_to<json::array>(manifest, region::managed::args_key));

                auto factory = [&ptr](Args... args) {
                    // Forward as lvalues: open_or_create's construction may view args
                    // (e.g. std::span over a vector), which cannot bind to an rvalue.
                    return std::move(ptr).template open_or_create<T>(EMU_FWD(args)...);
                };
                auto [ref, region] = EMU_UNWRAP(json::convert_and_call(factory, detail::converter{ctx}, args));
                ctx.keep_alive(std::move(region));
                return RequestFn{ ref };
            }(std::type_identity<typename RequestFn::args_tuple>{});
        }
    };

} // namespace spe

} // namespace sardine
