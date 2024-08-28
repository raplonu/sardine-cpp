#include <sardine/url.hpp>

#include <sardine/type.hpp>
#include <sardine/region/local.hpp>
#include <sardine/region/host.hpp>
#include <sardine/region/cuda/device.hpp>
#include <sardine/memory_converter.hpp>

namespace sardine
{

namespace detail
{
    // TODO: flatten the optional of result.
    // I think it's because we could try other regions if detail::bytes_from_url fails.
    result<bytes_and_device> bytes_from_url( url_view u ) {
        auto scheme = u.scheme();

        if ( scheme == region::host::url_scheme )
            return region::host::bytes_from_url( u );
        else if ( scheme == region::cuda::device::url_scheme )
            return region::cuda::device::bytes_from_url( u );
        else if ( scheme == local::url_scheme )
            // Needs to stay in last position, because it will always return a url.
            return local::bytes_from_url( u );

        return make_unexpected(error::url_unknown_scheme);
    }

    result<span_b> bytes_from_url( url_view u, emu::dlpack::device_type_t requested_device_type ) {
        return bytes_from_url(u)
              .and_then([requested_device_type]( bytes_and_device res ) -> result< span_b >
        {
            if (res.device.device_type == requested_device_type)
                return res.data;

            return convert_bytes(res, requested_device_type);
        });


    }

    result<url> url_from_bytes( span_cb bytes, bool allow_local ) {
        EMU_DEREF_RETURN_IF_TRUE(region::host::url_from_bytes(bytes));

        EMU_DEREF_RETURN_IF_TRUE(region::cuda::device::url_from_bytes(bytes));

        // Should be dead last, because it will always return a url.
        if (allow_local)
            EMU_DEREF_RETURN_IF_TRUE(local::url_from_bytes(bytes));

        return make_unexpected( error::url_resource_not_registered );
    }

} // namespace detail

    // result<span_b> bytes_from_url( url_view u, emu::dlpack::device_type_t device ) {
    //     EMU_DEREF_RETURN_IF_TRUE(detail::bytes_from_url(u, device));

    //     return make_unexpected(error::url_unknown_scheme);
    // }

    // result<url> url_from_bytes( span_cb bytes, emu::dlpack::device_t device , bool allow_local ) {
    //     EMU_DEREF_RETURN_IF_TRUE(detail::url_from_bytes(bytes, allow_local));

    //     return make_unexpected( error::url_resource_not_registered );
    // }

} // namespace sardine
