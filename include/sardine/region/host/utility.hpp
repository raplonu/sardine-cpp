#pragma once

#include <sardine/error.hpp>
#include <sardine/type.hpp>
#include <sardine/type/json_fwd.hpp>

#include <emu/assert.hpp>

#include <boost/interprocess/mapped_region.hpp>
#include <boost/interprocess/file_mapping.hpp>
#include <boost/interprocess/shared_memory_object.hpp>

#include <boost/uuid/uuid.hpp>

namespace sardine::region::host
{
    using m_region = boost::interprocess::mapped_region;

    using boost::uuids::uuid;

    inline constexpr auto shm_idenfier = "shm";
    inline constexpr auto file_idenfier = "file";
    inline constexpr auto local_idenfier = "local";

    inline constexpr auto kind_key = "kind";
    inline constexpr auto path_key = "path";
    inline constexpr auto pid_key = "pid";
    inline constexpr auto offset_key = "offset";
    inline constexpr auto size_key = "size";

    enum class ressource_kind {
        shm,
        file,
        local
    };

    inline auto format_as(ressource_kind r_kind) -> string_view {
        switch (r_kind) {
            case ressource_kind::shm  : return   shm_idenfier;
            case ressource_kind::file : return  file_idenfier;
            case ressource_kind::local: return local_idenfier;
        }
        EMU_UNREACHABLE;
    }

    inline auto ressource_kind_from(string_view id) -> result<ressource_kind> {
        if (id == shm_idenfier  ) return ressource_kind::shm;
        if (id == file_idenfier ) return ressource_kind::file;
        if (id == local_idenfier) return ressource_kind::local;

        EMU_RETURN_UN_EC_LOG(errc::host_unknow_region_kind,
            "Unknow region kind: {}", id);
    }


    // A pointer to a shared memory location.
    struct region_handle {
        cstring_view name;
        size_t offset;
        ressource_kind r_kind;
    };

    void tag_invoke( const json::value_from_tag&, json::value& jv, const ressource_kind& r_kind);

    json::result< ressource_kind > tag_invoke( const json::try_value_to_tag< ressource_kind >&, const json::value& jv );

} // namespace sardine::region::host
