#include <sardine/config.hpp>
#include <sardine/region/host.hpp>
#include <sardine/type/json.hpp>
#include <sardine/mapping_descriptor/default_mapping.hpp>

#include <sardine/memory/package.hpp>

#include <boost/lexical_cast.hpp>

namespace sardine::region::host
{

    struct memory_package : memory::interface::package
    {
        memory_package(span_b data, container_b region)
            : shm_data(data), region_(std::move(region))
        {}

        span_b bytes() override {
            return shm_data;
        }

        span_b region() override {
            return region_;
        }

        [[nodiscard]] dlpack::device_t device() const override {
            return {dlpack::device_type_t::kDLCPU, 0};
        }

    private:
        span_b shm_data;
        container_b region_;
    };

    static result<memory::s_package> make_package(const json::object& manifest) {
        auto r_kind = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_LOG( manifest, kind_key, ressource_kind,
            errc::host_manifest_invalid_kind,
            "Host region manifest is missing 'kind' field or it is not a valid value in manifest: {}", manifest);

        const auto offset = json::value_or<size_t>(manifest, offset_key, 0);
        const auto size = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_LOG(manifest, size_key, size_t,
            errc::host_manifest_invalid_size,
            "Host region manifest is missing 'size' field or it is not a valid value in manifest: {}", manifest);

        container_b region;

        // first check if the memory is already open.
        if (r_kind == ressource_kind::shm or r_kind == ressource_kind::file) {
            const fs::path path = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_LOG( manifest, path_key, string,
                errc::host_manifest_invalid_path,
                "Host region manifest is missing 'path' field or it is not a string in manifest: {}", manifest);

            switch (r_kind) {
                case ressource_kind::shm:
                    region = open_or_create_shm(path.filename().c_str(), size, /* read_only = */ false);
                    break;
                case ressource_kind::file:
                    region = open_or_create_file(path, size, /* read_only = */ false);
                    break;
                default:
                    EMU_UNREACHABLE;
            }

        } else if (r_kind == ressource_kind::local) {
            const string tag_str = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_LOG( manifest, path_key, string,
                errc::host_manifest_invalid_path,
                "Host region manifest is missing 'path' field or it is not a valid uuid in manifest: {}", manifest);

            auto tag = ::boost::lexical_cast<uuid>(tag_str);

            region = open_or_create_local(tag, size);
        } else {
            EMU_RETURN_UN_EC_LOG(errc::not_implemented, "`{}` kind is not implemented yet.", r_kind);
        }

        EMU_TRUE_OR_RETURN_UN_EC(offset <= region.size(), errc::host_manifest_offset_overflow);
        EMU_TRUE_OR_RETURN_UN_EC(size   <= region.size(), errc::host_manifest_size_overflow  );

        return std::make_shared<memory_package>(region.subcontainer(offset, size), std::move(region));
    }

} // namespace sardine::region::host

SARDINE_REGISTER_MEMORY_PACKAGE_FACTORY(
    sardine_region_host_package,
    sardine::region::host::manifest_scheme,
    sardine::region::host::make_package
);
