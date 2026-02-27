#pragma once

#include <sardine/type.hpp>
#include <sardine/buffer/interface.hpp>
#include <sardine/mapping_descriptor/interface.hpp>
#include <sardine/type/dlpack.hpp>

#include <emu/dlpack.hpp>

#include <memory>
#include <functional>

namespace sardine
{

    struct request_info
    {
        optional<dlpack::device_type_t> requested_dt;
    };

    template<typename T>
    constexpr request_info make_request_info() {
        return request_info{ emu::dlpack::device_type_of_if_supported<T>() };
    }

namespace buffer
{

namespace interface
{

    template<typename Ctx>
    struct package
    {

        virtual ~package() = default;

        virtual buffer::interface::producer<Ctx>& producer() = 0;
        virtual buffer::interface::consumer<Ctx>& consumer() = 0;

        virtual const sardine::interface::mapping_descriptor& mapping() const = 0;
    };

} // namespace interface

    template<typename Ctx>
    using s_package = std::shared_ptr< interface::package<Ctx> >;

    template<typename Ctx>
    result<s_package<Ctx>> manifest_to_package(const json::object& manifest, const request_info& info);

    template<typename Ctx>
    inline s_package<Ctx> manifest_to_package_or_throw(const json::object& manifest, const request_info& info) {
        return EMU_UNWRAP_RES_OR_THROW(manifest_to_package<Ctx>(manifest, info));
    }

} // namespace buffer

} // namespace sardine
