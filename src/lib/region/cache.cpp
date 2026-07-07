#include <sardine/region/cache.hpp>
#include <sardine/config.hpp>
#include <sardine/memory/package.hpp>
#include <sardine/type/json.hpp>

#include <fmt/format.h>

#include <boost/lexical_cast.hpp>

#include <list>
#include <filesystem>

namespace sardine::cache
{

    struct memory_package : memory::interface::package
    {
        memory_package(span_b data, container_b region)
            : shm_data_(data), region_(std::move(region))
        {}

        span_b bytes() override {
            return shm_data_;
        }

        span_b region() override {
            return region_;
        }

        [[nodiscard]] dlpack::device_t device() const override {
            return {dlpack::device_type_t::kDLCPU, 0};
        }

    private:
        span_b shm_data_;
        container_b region_;
    };

namespace detail
{

    using region::managed_t;


    managed_t get_next_managed_cache(size_t required_space) {
        static size_t current_idx = 0;
        const auto cache_name = fmt::format("sardine_cache_{}", current_idx++);
        EMU_DEBUG_LOGGER("Creating new cache {} and size {} bytes\n", cache_name, required_space);
        return region::managed::open_or_create(cache_name, required_space);
    }

    struct cache_manager {
        using cache_list_t = std::list<managed_t>;

    private:
        cache_manager() = default;
    public:
        static cache_manager& instance() {
            static cache_manager instance;
            return instance;
        }

        cache_list_t caches;

        managed_t request_cache(size_t required_space) {
            // Looking into existing caches
            for (auto& cache : caches) {
                if (cache.shm().get_free_memory() >= required_space)
                    return cache;
            }
            // Creating a new cache until we find one with enough space
            caches.emplace_back(get_next_managed_cache(required_space * 2));
            return caches.back();
        }
    };

    managed_t get_managed_cache(size_t required_space)
    {
        return cache_manager::instance().request_cache(required_space);
    }

} // namespace detail

    void clear()
    {
        // removes all files in /dev/shm that start with "sardine_cache_"
        constexpr std::string_view prefix = "sardine_cache_";
        // std::filesystem::path shm_dir = "/dev/shm";

        for (const auto& entry : std::filesystem::directory_iterator(shm_path_prefix))
        {
            if (entry.is_regular_file() && entry.path().filename().string().starts_with(prefix))
            {
                EMU_DEBUG_LOGGER("Removing {}\n", entry.path().string());
                std::filesystem::remove(entry.path());
            }
        }
    }

namespace manifest
{

    json::object create_cache_data_manifest(
        uuid tag, size_t entity_size
    ) {
        return json::object{
            {region::managed::path_key, to_string(tag)},
            {region::managed::entity_size_key, entity_size}
        };
    }

} // namespace manifest

    cache_issuer::cache_issuer(uuid tag)
        : tag(tag)
    {}

    cache_issuer::cache_issuer()
        : tag(nullopt)
    {}

    json::object cache_issuer::make_data_manifest(size_t entity_size) const {
        return manifest::create_cache_data_manifest(tag.value_or(generate_uuid()), entity_size);
    }

    std::string_view cache_issuer::scheme() const {
        return manifest_scheme;
    }

    json::object cache_issuer::make_pointer_impl() const {
        return json::object{
            {scheme_key, scheme()},
            {region::managed::path_key, to_string(tag.value_or(generate_uuid()))}
        };
    }

    json::result< pointer > tag_invoke( const json::try_value_to_tag< pointer >&, const json::value& jv) {
        const auto path = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_INTERNAL( jv, region::managed::path_key, std::string);

        const auto tag = boost::lexical_cast<uuid>( path );

        return pointer{tag};
    }

    result<memory::s_package> make_package(const json::object& manifest)
    {
        const auto path = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_LOG( manifest, region::managed::path_key, std::string,
            errc::managed_manifest_invalid_path,
            "Managed region manifest is missing 'path' field or it is not a string in manifest: {}", manifest);

        const auto tag = boost::lexical_cast<uuid>( path );

        const auto entity_size = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_LOG(manifest, region::managed::entity_size_key, size_t,
            errc::managed_manifest_invalid_size,
            "Managed region manifest is missing 'entity_size' field or it is not a number in manifest: {}", manifest);

        auto [data, managed] = cache::request<span_b>(tag, entity_size);

        container_b region = managed.region();

        EMU_TRUE_OR_RETURN_UN_EC(entity_size <= region.size(), errc::host_manifest_size_overflow  );

        return std::make_shared<memory_package>(data, std::move(region));
    }

} // namespace sardine::cache

SARDINE_REGISTER_MEMORY_PACKAGE_FACTORY(
    sardine_cache_package,
    sardine::cache::manifest_scheme,
    sardine::cache::make_package
);
