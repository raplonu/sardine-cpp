#include <sardine/memory/package.hpp>

#include <sardine/memory_converter.hpp>
#include <sardine/type/json.hpp>

#include <emu/associative_container.hpp>

namespace sardine::memory
{

    using memory_registry = emu::unordered_map<string, package_factory>;

    memory_registry& memory_registry_instance() {
        static memory_registry map;
        return map;
    }

    void register_memory_package_factory(string&& scheme_name, package_factory&& creator) {
        memory_registry_instance().emplace(std::move(scheme_name), std::move(creator));
    }

    result<s_package> manifest_to_memory_package(const json::object& manifest, const request_info& info) {
        json::string scheme = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO(manifest, scheme_key, json::string);

        const auto& mri = memory_registry_instance();
        auto it = mri.find(string_view(scheme));

        if (it != mri.end()) {
            auto data_manifest = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO(manifest, data_key, json::object);

            auto res = EMU_UNWRAP(it->second(data_manifest));

            return convert_bytes(res, info);
        }

        EMU_RETURN_UN_EC_LOG(errc::manifest_invalid_scheme,
            "No memory package found for scheme: {}", string_view(scheme));
    }

} // namespace sardine::memory
