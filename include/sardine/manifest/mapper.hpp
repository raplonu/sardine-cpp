#pragma once

#include <sardine/concepts.hpp>
#include <sardine/type.hpp>
#include <sardine/type/json.hpp>
#include <sardine/utility.hpp>

namespace sardine
{

namespace detail
{
    template<cpts::context Ctx>
    struct converter
    {
        Ctx& ctx;

        template<typename T>
        auto operator()(const json::value& jv) -> result<T> {
            return ctx.template from_manifest<T>(jv);
        }
    };

    template<cpts::context Ctx>
    converter(Ctx&) -> converter<Ctx>;

} // namespace detail

namespace spe
{

    // --- Maker: T → json manifest -----------------------------------------
    //
    // Split from the reader so a type only needs to opt into one side. Types
    // like Barrier expose make_manifest without a from_manifest (their
    // manifest is consumed by Waiter/Notifier), and Waiter/Notifier expose
    // from_manifest without a make_manifest. Keeping the two halves
    // independent means neither has to fake the other side.

    template<typename T>
    struct default_manifest_maker;

    // Static T::make_manifest wins over the generic JSON path.
    template<cpts::has_make_manifest T>
    struct default_manifest_maker<T>
    {
        template<typename... Args>
        static auto make_manifest(Args&&... args) {
            return T::make_manifest(EMU_FWD(args)...);
        }
    };

    template<cpts::has_json_to T>
    struct default_manifest_maker<T>
    {
        static json::value make_manifest(const T& value) {
            return json::value(value);
        }
    };

    template<typename T>
    struct manifest_maker : default_manifest_maker<T> {};


    // --- Reader: json manifest → T ----------------------------------------

    template<typename T>
    struct default_manifest_reader;

    template<cpts::has_from_manifest T>
    struct default_manifest_reader<T>
    {
        // Recursively the most derived of the arguments' minimal contexts.
        using minimal_context_type = from_manifest_minimal_context_t<decltype(&T::from_manifest)>;

        template<cpts::context Ctx>
        static auto from_manifest(Ctx& ctx, const json::value& jv) -> result<T> {
            auto array = SARDINE_JSON_UNWRAP(jv.try_as_array()).get(); //TODO: find something cleaner

            detail::converter converter{ctx};
            return json::convert_and_call(T::from_manifest, converter, array);
        }
    };

    template<cpts::has_json_from T>
    struct default_manifest_reader<T>
    {
        // Plain JSON values need nothing from the context.
        using minimal_context_type = sardine::context;

        template<cpts::context Ctx>
        static auto from_manifest(const Ctx&, const json::value& jv) -> result<T> {
            return json::as_sardine_result(try_value_to<T>(jv));
        }
    };

    template<typename T>
    struct manifest_reader : default_manifest_reader<T> {};

} // namespace spe

} // namespace sardine
