#pragma once

#include <sardine/concepts.hpp>
#include <sardine/type.hpp>
#include <sardine/type/json.hpp>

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

    template<typename T>
    struct default_manifest_mapper;

    /**
     * @brief A default manifest mapper for converting values to and from JSON manifests.
     *
     * This is the default behavior for types that do not have a specialized manifest_mapper. It provides methods to create a JSON manifest from a value and to convert a JSON manifest back to the original value.
     *
     * @tparam T
     */
    template<typename T>
        requires cpts::has_json_from<T> && cpts::has_json_to<T> and (not cpts::tensor_based<T>)
    struct default_manifest_mapper<T>
    {
        // using value_type = T;

        static json::value make_manifest(const T& value) {
            return json::value(value);
        }

        template<cpts::context Ctx>
        static auto from_manifest(const Ctx&, const json::value& jv) -> result<T> {
            return json::as_sardine_result(try_value_to<T>(jv));
        }
    };

    template<cpts::manifest_aware T>
    struct default_manifest_mapper<T>
    {
        // using value_type = boost::callable_traits::return_type_t<decltype(&T::from_manifest)>;

        template<typename... Args>
        static auto make_manifest(Args&&... args) {
            return T::make_manifest(EMU_FWD(args)...);
        }

        template<cpts::context Ctx>
        static auto from_manifest(Ctx& ctx, const json::value& jv) -> result<T> {
            auto array = SARDINE_JSON_UNWRAP(jv.try_as_array()).get(); //TODO: find something cleaner

            detail::converter converter{ctx};
            return json::convert_and_call(T::from_manifest, converter, array);
        }
    };

    template<typename T>
    struct manifest_mapper : default_manifest_mapper<T>
    {

    };

} // namespace spe

} // namespace sardine