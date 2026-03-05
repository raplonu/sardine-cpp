#include <sardine/package/sequenced.hpp>

#include <sardine/type.hpp>
#include <sardine/type/json.hpp>
#include <sardine/error.hpp>
#include <sardine/package/memory.hpp>
#include <sardine/buffer/native.hpp>
#include <sardine/mapping_descriptor/default_mapping.hpp>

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

namespace detail
{

    struct memory_to_buffer_package : sequenced::interface::package
    {
        sardine::memory::s_package mem_pkg;

        buffer::native::producer<sequenced::context> prod;
        buffer::native::consumer<sequenced::context> cons;

        default_mapping_descriptor mapping_;

        memory_to_buffer_package(sardine::memory::s_package mem_pkg, default_mapping_descriptor mapping)
            : mem_pkg(std::move(mem_pkg))
            , prod(this->mem_pkg->bytes())
            , cons(this->mem_pkg->bytes())
            , mapping_(std::move(mapping))
        {}

        buffer::interface::producer<sequenced::context>& producer() override {
            return prod;
        }

        buffer::interface::consumer<sequenced::context>& consumer() override {
            return cons;
        }

        const sardine::interface::mapping_descriptor& mapping() const override {
            return mapping_;
        }
    };

} // namespace detail


    template<>
    result<s_package<sequenced::context>> manifest_to_package<sequenced::context>(const json::object& manifest, const request_info& info) {
        json::string scheme = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO(manifest, scheme_key, json::string);

        {
            const auto& bri = sequenced::buffer_registry_instance();
            auto it = bri.find(string_view(scheme));

            if (it != bri.end())
                return it->second(manifest, info);
        }
        {
            auto s_pkg = EMU_UNWRAP(sardine::memory::manifest_to_memory_package(manifest, info));
            auto mapping = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO(manifest, mapping_key, default_mapping_descriptor);

            return make_shared<detail::memory_to_buffer_package>(std::move(s_pkg), std::move(mapping));
        }

        EMU_RETURN_UN_EC_LOG(errc::manifest_invalid_scheme,
            "No buffer package found for scheme: {}", string_view(scheme));
    }

} // namespace buffer

} // namespace sardine
