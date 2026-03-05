#pragma once

#include <sardine/type.hpp>
#include <sardine/utility.hpp>
#include <sardine/error.hpp>
#include <sardine/type/json.hpp>
#include <sardine/package/memory.hpp>
#include <sardine/mapping_descriptor/type_mapper.hpp>

#include <boost/callable_traits.hpp>

#include <functional>

namespace sardine
{

namespace cpts
{

    template<typename T>
    concept manifest_aware = requires(const T& t, const json::object& v) {
        { T::from_manifest(v) };
    };

} // namespace cpts

    struct manifest_request_ref
    {
        std::reference_wrapper<const json::value> manifest;
        std::reference_wrapper<const interface::mapping_descriptor> mapping_desc;

        const json::value& value_manifest() const{
            return manifest.get();
        }

        const interface::mapping_descriptor& mapping() const {
            return mapping_desc.get();
        }
    };

    struct manifest_request
    {
        json::value manifest;
        std::shared_ptr<interface::mapping_descriptor> mapping_desc;

        const json::value& value_manifest() const{
            return manifest;
        }

        const interface::mapping_descriptor& mapping() const {
            return *mapping_desc;
        }

        operator manifest_request_ref() const {
            return manifest_request_ref{std::ref(manifest), std::ref(*mapping_desc)};
        }

        template<typename ManifestFactory>
        json::object map_with(ManifestFactory&& factory)
        {
            return factory.make_manifest(manifest);
        }
    };

namespace detail
{

    template<typename T>
    auto from_manifest(const json::object& manifest) -> result<T>{
        using type = emu::rm_cvref<T>;

        constexpr auto info = make_request_info<type>();

        auto pkg = EMU_UNWRAP( memory::manifest_to_memory_package(manifest, info) );
        auto mapping = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO(manifest, mapping_key, default_mapping_descriptor);

        return sardine::mapper_from_mapping< type >(mapping)
            .and_then([pkg = std::move(pkg)](auto mapper) -> result<T> {
                auto bytes = pkg->bytes();
                return std::move(mapper).convert(container_b(bytes, emu::capsule(std::move(pkg))));
            });
    }

} // namespace detail

    template<typename T>
    auto from_manifest(const json::object& manifest) -> result<T> {
        using type = T;
        using factory_type = decltype(type::from_manifest);

        using factory_args = boost::callable_traits::args_t<factory_type>;

        static_assert(std::tuple_size_v<factory_args> >= 2, "Manifest factory must at least takes 2 arguments");

        // First argument is the payload manifest, second is the type.
        using requested_type = std::tuple_element_t<1, factory_args>;

        auto payload_manifest = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO(manifest, payload_key, json::value);

        auto requested_value = EMU_UNWRAP(detail::from_manifest<requested_type>(manifest));

        return T::from_manifest(payload_manifest, std::move(requested_value));
        
    }

    template<typename T>
    auto from_manifest_or_throw(const json::object& manifest) -> decltype(auto) {
        decltype(auto) res = EMU_UNWRAP_RES_OR_THROW(from_manifest<T>(manifest));

        return unwrap_ref(res);
    }

namespace manifest
{

    inline json::object create_manifest(string_view scheme, json::object data, json::object mapping) {
        return json::object{
            {scheme_key, scheme},
            {data_key, std::move(data)},
            {mapping_key, std::move(mapping)}
        };
    }

    template<typename T, typename... Args>
    inline auto make_manifest_request(Args&&... args) -> manifest_request {
        //TODO: Check that T is constructible from Args and some memory.
        // static_assert()

        return T::make_manifest_request(std::forward<Args>(args)...);
    }

} // namespace manifest

} // namespace sardine
