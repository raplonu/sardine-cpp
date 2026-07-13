#pragma once

#include <sardine/type.hpp>
#include <sardine/fwd.hpp>

#include <fmt/format.h>

#include <boost/interprocess/shared_memory_object.hpp>
#include <boost/hana/core/make.hpp>
#include <boost/callable_traits/args.hpp>

#include <type_traits>
#include <stdexcept>
#include <ranges>
#include <tuple>

namespace sardine
{

    // Forward declaration so the metaprogramming below can query each argument's
    // reader without pulling in <sardine/manifest/mapper.hpp> (which includes this
    // header). Only instantiated later, once the real specializations are visible.
namespace spe
{
    template<typename T>
    struct manifest_reader;
}

    // --- minimal context type computation ---------------------------------
    //
    // Each type resolvable from a manifest has a `minimal_context_type`: the
    // least-derived context able to resolve it. A reader may declare one; if it
    // does not, sardine::context (the floor) is assumed — so only readers needing
    // a *more derived* context (e.g. sequenced buffers) have to opt in. A
    // manifest-aware type resolves each argument of its static `from_manifest`
    // recursively, so its own minimal context is the *most derived* of its
    // arguments' minimal contexts. All those contexts must sit on a single
    // inheritance line; otherwise no context satisfies every argument.

namespace detail
{
    // minimal_context_of<T>: the reader's declared minimal_context_type, or
    // sardine::context when it declares none.
    template<typename T, typename = void>
    struct minimal_context_of_impl
    {
        using type = context;
    };

    template<typename T>
    struct minimal_context_of_impl<T, std::void_t<typename spe::manifest_reader<T>::minimal_context_type>>
    {
        using type = typename spe::manifest_reader<T>::minimal_context_type;
    };

    // The more-derived of two context types, asserting they are comparable.
    template<typename A, typename B>
    struct more_derived_context
    {
        static_assert(std::is_base_of_v<A, B> or std::is_base_of_v<B, A>,
            "sardine: incompatible minimal context types — two from_manifest "
            "arguments require context types that are not on a single inheritance "
            "line (e.g. sequenced vs cuda). They must form a strict chain.");

        using type = std::conditional_t<std::is_base_of_v<A, B>, B, A>;
    };

} // namespace detail

    template<typename T>
    using minimal_context_of = typename detail::minimal_context_of_impl<T>::type;

    // Fold a pack of context types to the most derived; sardine::context is the
    // identity/floor, so an empty pack (or all-plain arguments) yields context.
    template<typename... Cs>
    struct most_derived_context
    {
        using type = context;
    };

    template<typename C, typename... Rest>
    struct most_derived_context<C, Rest...>
    {
        using type = typename detail::more_derived_context<
            C, typename most_derived_context<Rest...>::type>::type;
    };

    template<typename... Cs>
    using most_derived_context_t = typename most_derived_context<Cs...>::type;

namespace detail
{
    template<typename ArgsTuple>
    struct from_manifest_minimal_context;

    template<typename... Args>
    struct from_manifest_minimal_context<std::tuple<Args...>>
    {
        using type = most_derived_context_t< minimal_context_of<std::remove_cvref_t<Args>>... >;
    };

} // namespace detail

    // The minimal context required to resolve a type whose static `from_manifest`
    // is `Fn`: the most derived of the minimal contexts of each of its arguments.
    template<typename Fn>
    using from_manifest_minimal_context_t =
        typename detail::from_manifest_minimal_context< boost::callable_traits::args_t<Fn> >::type;

} // namespace sardine

namespace sardine
{
    // template<typename T>
    // inline byte* b_ptr_of(const T* t) {
    //     return const_cast<byte*>(reinterpret_cast<const byte*>(t));
    // }

    // template<typename T>
    // inline byte* b_ptr_of(std::span<T> s) {
    //     return b_ptr_of(s.data());
    // }

    // template<typename T>
    // inline void* v_ptr_of(const T* t) {
    //     return const_cast<void*>(reinterpret_cast<const void*>(t));
    // }

    // template<typename T>
    // inline void* v_ptr_of(std::span<T> s) {
    //     return v_ptr_of(s.data());
    // }

    template<typename T>
    constexpr auto wrap_ref(T&& t) noexcept {
        if constexpr (emu::is_ref<T>)
            return std::ref(t);
        else
            return t;
    }

    template<typename T>
    auto unwrap_ref(T&& value) -> decltype(auto) {
        // if constexpr (emu::cpts::specialization_of<decltype(value), std::reference_wrapper>)
        //     return EMU_FWD(value).get();
        // else
            return EMU_FWD(value);
    }

    template<typename T>
    auto unwrap_ref(std::reference_wrapper<T> value) -> T& {
        // if constexpr (emu::cpts::specialization_of<decltype(value), std::reference_wrapper>)
            return value.get();
        // else
        //     return EMU_FWD(value);
    }

    inline bool is_contained(span_cb region, span_cb data) {
        // Check if data is entirely within the region
        return (data.data() >= region.data()) &&
            (data.data() + data.size() <= region.data() + region.size());
    }


    // template<typename T>
    // constexpr result<T> as_result(boost::system::result<T> res) {
    //     if (res)
    //         return wrap_ref(res.value());
    //     else
    //         return unexpected(res.error());
    // }

    inline void remove(cstring_view name) {
        boost::interprocess::shared_memory_object::remove(name.c_str());
    }

    // auto split_string(std::string_view words, std::string_view delim = " ") {
    //     return std::views::split(words, delim) | std::views::transform([](auto sr) {
    //         return std::string_view(&*sr.begin(), std::ranges::distance(sr));
    //     });
    // }

    // Handle reference, span and mdspan
    // converts a value to a span of bytes, automatically detect constness

namespace detail
{
        template<typename View>
        struct as_span_of_bytes
        {

            template<typename ActualView>
            static constexpr auto as_span(ActualView&& value) {

                if constexpr (emu::cpts::span< View >) {
                    return emu::as_auto_bytes(value);
                } else if constexpr (emu::cpts::mdspan< View >) {
                    return emu::as_auto_bytes(std::span{value.data_handle(), value.mapping().required_span_size()});
                } else {
                    return emu::as_auto_bytes(std::span{&value, 1});
                }
            }
        };

        template<emu::cpts::any_string_view Str>
        struct as_span_of_bytes<Str> {
            static constexpr auto as_span(const Str& value) -> span_cb {
                return std::as_bytes(std::span(value));
            }
        };

        // template<typename View>
            // requires (not std::same_as<emu::decay<View>, nanobind::ndarray<>>)

} // namespace detail



    template<typename T>
    constexpr auto as_span_of_bytes(T&& value) {
        return detail::as_span_of_bytes< emu::rm_cvref<T> >::as_span(std::forward<T>(value));
    }


namespace detail
{

    template<typename T, typename Tuple>
    struct is_constructible_from_tuple_args : std::false_type {};

    template<typename T, typename ...Args>
    struct is_constructible_from_tuple_args<T, std::tuple<Args...>> : std::is_constructible<T, Args...> {};

} // namespace detail

    template<typename T, typename ...Args>
    constexpr bool is_constructible_from_tuple_args_v = detail::is_constructible_from_tuple_args<T, Args...>::value;

    uuid generate_uuid();

    // template<typename Map, typename Key, typename Fn>
    // auto auto_emplace(Map & map, const Key & key, Fn && fn) {

    //     using result_type = std::invoke_result_t<Fn>;

    //     if constexpr (std::is_constructible_v<typename Map::mapped_type, result_type>)
    //         return map.emplace(key, fn());
    //     else
    //     {
    //         static_assert(
    //             is_constructible_from_tuple_args_v<typename Map::mapped_type, result_type>,
    //             "Mapped type is not constructible from the result of the function"
    //         );

    //         return map.emplace(
    //             std::piecewise_construct,
    //             std::forward_as_tuple(key),
    //             fn());
    //     }
    // }

    // template<typename Map, typename Key, typename Fn>
    // auto find_or_emplace(Map & map, const Key & key, Fn && fn)
    // {
    //     auto it = map.find(key);
    //     if (it == map.end())
    //         it = auto_emplace(map, key, fn).first;
    //     return it;
    // }

    // template<typename Map, typename Key, typename Fn>
    // auto emplace_or_throw(Map & map, const Key & key, Fn && fn)
    // {
    //     auto it = map.find(key);
    //     if (it != map.end())
    //         throw std::runtime_error("Key already exists");
    //     return auto_emplace(map, key, fn).first;
    // }

    using boost::hana::make;

} // namespace sardine
