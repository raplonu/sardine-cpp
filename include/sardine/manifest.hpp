#pragma once

#include <sardine/type.hpp>
#include <sardine/utility.hpp>
#include <sardine/error.hpp>
#include <sardine/type/json.hpp>
#include <sardine/package/memory.hpp>
#include <sardine/mapping_descriptor/type_mapper.hpp>

namespace sardine
{

namespace cpts
{

    template<typename T>
    concept manifest_aware = requires(const T& t, const json::object& v) {
        { T::from_manifest(v) };
    };

} // namespace cpts

namespace detail
{

    template<typename T>
    auto from_manifest(const json::object& manifest) -> result<T>{
        using type = emu::rm_cvref<T>;

        constexpr auto maybe_requested_dt = emu::dlpack::device_type_of_if_supported<type>();

        auto pkg = EMU_UNWRAP( memory::manifest_to_memory_package(manifest, maybe_requested_dt) );

        return sardine::mapper_from_mapping< type >(pkg->mapping())
            .and_then([pkg = std::move(pkg)](auto mapper) -> result<T> {
                auto bytes = pkg->bytes();
                return std::move(mapper).convert(container_b(bytes, emu::capsule(std::move(pkg))));
            });
    }

} // namespace detail

    template<typename T>
    auto from_manifest(const json::object& manifest) {

        if constexpr (cpts::manifest_aware<T>)
            return T::from_manifest(manifest);
        else
            return detail::from_manifest<T>(manifest);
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

} // namespace manifest

} // namespace sardine
