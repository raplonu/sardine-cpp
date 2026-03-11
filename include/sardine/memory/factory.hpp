#pragma once

#include <sardine/memory/interface.hpp>
#include <sardine/memory/package.hpp>
#include <sardine/type/json.hpp>
#include <sardine/mapping_descriptor/interface.hpp>
#include <sardine/mapping_descriptor/type_mapper.hpp>

#include <tuple>

namespace sardine::memory
{

    struct factory
    {
        virtual ~factory() = default;

        virtual string_view scheme() const = 0;

        virtual json::object make_data_manifest(size_t byte_size) const = 0;

        virtual json::object make_manifest(const sardine::interface::mapping_descriptor& mapping) const;
        
    };

    template<typename T>
    struct request
    {        
        using access_type = access_type_of<T>;

        access_type value;

        package pkg;

    };
    
    template<typename T>
    result< request<T> > request_from_manifest(const json::object& manifest) {
        using type = T;

        constexpr auto info = make_request_info<type>();

        auto pkg = EMU_UNWRAP( package::from_manifest(manifest, info) );
        auto mapping = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO(manifest, mapping_key, default_mapping_descriptor);

        return sardine::mapper_from_mapping< type >(mapping)
            .map([pkg = std::move(pkg)] (auto mapper) mutable {
                return request<type>{
                    .value = std::move(mapper).convert(pkg.bytes()),
                    .pkg = std::move(pkg)
                };
            });
    }

    template<typename T>
    json::result< request<T> > tag_invoke( const json::try_value_to_tag< request<T> >&, const json::value& jv) {
        const auto obj = EMU_UNWRAP(json::bj::try_value_to<json::object>(jv));

        return json::as_boost_json_result<request<T>>(request_from_manifest<T>(obj));
    }

    struct manifest {
        json::object manifest_;

        template<typename T>
        result<request<T>> access() const {
            return request_from_manifest<T>(manifest_);
        }
    };

    json::result< manifest > tag_invoke( const json::try_value_to_tag< manifest >&, const json::value& jv);

} // namespace sardine::memory
