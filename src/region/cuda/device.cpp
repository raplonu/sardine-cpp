#include <sardine/region/cuda/device.hpp>
#include <sardine/region/cuda/device/manager.hpp>
#include <sardine/error.hpp>

#include <boost/lexical_cast.hpp>

namespace sardine::region::cuda::device
{

    span_b open(string name) {
        return manager::instance().open(name);
    }

    span_b create(string name, size_t size, device_t device) {
        return manager::instance().create(name, size, device);
    }

    // span_b open_or_create(string name, size_t size, device_t device) {
    //     throw std::runtime_error("open_or_create is not supported for device regions.");
    //     // return manager::instance().open_or_create(name, size, device);
    // }

    optional<shm_handle> find_handle(const byte* ptr) {
        return manager::instance().find_handle(ptr);
    }

    optional<url> url_from_bytes(span_cb data) {
        return find_handle(data.data()).map([&](shm_handle handle) {
            return sardine::url(fmt::format("{}://{}/{}/{}", url_scheme, handle.name, handle.offset, data.size()));
        });
    }

    result<span_b> bytes_from_url(url_view url) {
        auto data = open(url.host());

        auto segments = url.segments();

        if (segments.size() != 2)
            return make_unexpected(error::cuda_url_invalid_path);

        auto seg = segments.begin();

        auto offset = boost::lexical_cast<size_t>(*seg);
        if (offset > data.size())
            return make_unexpected(error::cuda_url_offset_overflow);

        seg++;

        auto size = boost::lexical_cast<size_t>(*seg);
        if (offset + size > data.size())
            return make_unexpected(error::cuda_url_size_overflow);

        return data.subspan(offset, size);
    }

// namespace detail
// {

//     optional<url> url_of(emu::cuda::span<const byte> data) {
//         return find_handle(data.data()).map([&](shm_handle handle) {

//             return sardine::url(fmt::format("{}://{}/{}/{}", url_scheme, handle.name, handle.offset, data.size()));
//         });
//     }

//     span_b from_url(url_view url) {
//         auto data = open(url.host());

//         auto path = url.path();

//         // get the path and ignore the first '/'
//         auto path_v = string_view(path).substr(1);

//         if (path_v.size() <= 1)
//             throw std::runtime_error(fmt::format("Invalid url {}: path {} is invalid", url, path_v));

//         auto slash_count = std::ranges::count(path_v, '/');
//         if (slash_count != 1)
//             throw std::runtime_error(fmt::format("Invalid url {}: path {} should only contains 2 elements in path", url, path_v));

//         auto slash_pos = path_v.find('/');
//         if (slash_pos == string::npos)
//             throw std::runtime_error(fmt::format("Invalid url {}: path {} should only contains 2 elements in path", url, path_v));

//         auto offset = boost::lexical_cast<size_t>(path_v.substr(0, slash_pos));
//         if (offset > data.size())
//             throw std::runtime_error(fmt::format("Invalid url {}: offset {} is out of range, limit is {}", url, offset, data.size()));

//         auto size = boost::lexical_cast<size_t>(path_v.substr(slash_pos + 1));
//         if (offset + size > data.size())
//             throw std::runtime_error(fmt::format("Invalid url {}: size {} is out of range, limit is {}", url, size, data.size() - offset));

//         return data.subspan(offset, size);
//     }

// } // namespace detail

} // namespace sardine::region::cuda::device
