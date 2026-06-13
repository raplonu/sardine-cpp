#pragma once

#include <sardine/region/managed.hpp>
#include <sardine/region/cache.hpp>
#include <sardine/type/json_fwd.hpp>

#include <boost/callable_traits/return_type.hpp>

#include <tuple>
#include <variant>

namespace sardine::memory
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

} // namespace sardine::managed::memory
