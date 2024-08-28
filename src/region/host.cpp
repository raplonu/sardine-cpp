#include <sardine/region/host.hpp>
#include <sardine/region/host/manager.hpp>
#include <sardine/error.hpp>

#include <boost/lexical_cast.hpp>

namespace sardine::region::host
{

    span_b open(string name) {
        return manager::instance().open(name);
    }

    span_b create(string name, size_t file_size) {
        return manager::instance().create(name, file_size);
    }

    span_b open_or_create(string name, size_t file_size) {
        return manager::instance().open_or_create(name, file_size);
    }

    optional<shm_handle> find_handle(const byte* ptr) {
        return manager::instance().find_handle(ptr);
    }

    optional<url> url_from_bytes(span_cb data) {
        return find_handle(data.data()).map([&](shm_handle handle) {
            return sardine::url(fmt::format("{}://{}/{}/{}", url_scheme, handle.name, handle.offset, data.size()));
        });
    }

    result<bytes_and_device> bytes_from_url(url_view url) {
        auto data = open(url.host());

        auto segments = url.segments();

        if (segments.size() != 2)
            return make_unexpected(error::host_url_invalid_path);

        auto seg = segments.begin();

        auto offset = boost::lexical_cast<size_t>(*seg);
        if (offset > data.size())
            return make_unexpected(error::host_url_offset_overflow);

        seg++;

        auto size = boost::lexical_cast<size_t>(*seg);
        if (offset + size > data.size())
            return make_unexpected(error::host_url_size_overflow);

        return bytes_and_device{
            .region=data,
            .data=data.subspan(offset, size),
            .device={
                .device_type=emu::dlpack::device_type_t::kDLCPU,
                .device_id=0
            }
        };
    }

} // namespace sardine::region::host
