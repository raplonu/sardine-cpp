#include <sardine/sequenced/package.hpp>

#include <sardine/type.hpp>
#include <sardine/error.hpp>
#include <sardine/type/json.hpp>

#include <emu/associative_container.hpp>

namespace sardine
{

namespace sequenced
{

namespace
{

    using package_registry = emu::unordered_map<string, package_factory>;

    package_registry& buffer_registry_instance() {
        static package_registry map;
        return map;
    }

} // namespace

    void register_package_factory(string&& scheme_name, package_factory&& creator) {
        buffer_registry_instance().emplace(std::move(scheme_name), std::move(creator));
    }

} // namespace sequenced

namespace buffer
{

    template<>
    result<s_package<sequenced::context>> manifest_to_buffer_package<sequenced::context>(sequenced::context& ctx, const json::object& manifest, const request_info& info) {
        json::string scheme = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO(manifest, scheme_key, json::string);

        {
            const auto& bri = sequenced::buffer_registry_instance();
            auto it = bri.find(string_view(scheme));

            if (it != bri.end()) {
                auto data_manifest = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO(manifest, data_key, json::object);

                return it->second(ctx, data_manifest, info);
            }
        }

        EMU_RETURN_UN_EC_LOG(errc::manifest_invalid_scheme,
            "No buffer package found for scheme: {}", string_view(scheme));
    }

} // namespace buffer

} // namespace sardine
