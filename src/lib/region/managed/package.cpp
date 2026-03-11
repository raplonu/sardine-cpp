#include <sardine/region/managed.hpp>
#include <sardine/type/json.hpp>
#include <sardine/mapping_descriptor/interface.hpp>
#include <sardine/mapping_descriptor/default_mapping.hpp>
#include <sardine/cache.hpp>

#include <sardine/memory/package.hpp>

 #include <boost/lexical_cast.hpp>

namespace sardine::region::managed
{

    struct memory_package : memory::interface::package
    {
        span_b shm_data;
        container_b region_;

        memory_package(span_b data, container_b region)
            : shm_data(data), region_(std::move(region))
        {}

        span_b bytes() override {
            return shm_data;
        }

        span_b region() override {
            return region_;
        }

        dlpack::device_t device() const override {
            return {dlpack::device_type_t::kDLCPU, 0};
        }


    };

    result<memory::s_package> make_package(const json::object& manifest) {
        
        const auto offset = json::value_or<size_t>(manifest, offset_key, 0);

        const auto entity_size = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_LOG(manifest, entity_size_key, size_t,
            errc::managed_manifest_invalid_size,
            "Managed region manifest is missing 'entity_size' field or it is not a number in manifest: {}", manifest);


        const auto shm_size = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_LOG(manifest, shm_size_key, size_t,
            errc::managed_manifest_invalid_size,
            "Managed region manifest is missing 'size' field or it is not a number in manifest: {}", manifest);

        const auto shm_final_size = std::max(shm_size, offset + entity_size + segment_manager::get_min_size());
        
        auto path = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_LOG( manifest, path_key, std::string,
            errc::managed_manifest_invalid_path,
            "Managed region manifest is missing 'path' field or it is not a string in manifest: {}", manifest);

        auto entity_name = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_LOG( manifest, entity_key, char_ptr_owner,
            errc::managed_manifest_invalid_entity,
            "Managed region manifest is missing 'entity' field or it is not a string in manifest: {}", manifest);

        auto managed = open_or_create(path, shm_final_size);
        
        container_b region = managed.region();

        auto data = managed.open_or_create<span_b>(entity_name, offset + entity_size).subspan(offset, entity_size);

        EMU_TRUE_OR_RETURN_UN_EC(offset        <= region.size(), errc::host_manifest_offset_overflow);
        EMU_TRUE_OR_RETURN_UN_EC(offset + entity_size <= region.size(), errc::host_manifest_size_overflow  );

        return std::make_shared<memory_package>(data, std::move(region));
    }

    result<memory::s_package> cache_make_package(const json::object& manifest) {
        
        const auto offset = json::value_or<size_t>(manifest, offset_key, 0);

        const auto entity_size = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_LOG(manifest, entity_size_key, size_t,
            errc::managed_manifest_invalid_size,
            "Managed region manifest is missing 'entity_size' field or it is not a number in manifest: {}", manifest);

        auto path = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_LOG( manifest, path_key, std::string,
            errc::managed_manifest_invalid_path,
            "Managed region manifest is missing 'path' field or it is not a string in manifest: {}", manifest);

        auto tag = boost::lexical_cast<uuid>( path );

        auto [data, managed] = cache::request<span_b>(tag, offset + entity_size);
        
        container_b region = managed.region();

        EMU_TRUE_OR_RETURN_UN_EC(offset        <= region.size(), errc::host_manifest_offset_overflow);
        EMU_TRUE_OR_RETURN_UN_EC(offset + entity_size <= region.size(), errc::host_manifest_size_overflow  );

        return std::make_shared<memory_package>(data, std::move(region));
    }

} // namespace sardine::region::managed

SARDINE_REGISTER_MEMORY_PACKAGE_FACTORY(
    sardine_region_managed_package,
    sardine::region::managed::manifest_scheme,
    sardine::region::managed::make_package
);

SARDINE_REGISTER_MEMORY_PACKAGE_FACTORY(
    sardine_cache_package,
    sardine::region::managed::cache_manifest_scheme,
    sardine::region::managed::cache_make_package
);
