#include <sardine/type.hpp>
#include <sardine/type/url.hpp>
#include <sardine/url.hpp>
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

namespace detail
{

    struct host_device_memory_table : std::unordered_map<span_b, span_b> {
        static host_device_memory_table& instance() {
            static host_device_memory_table table;
            return table;
        }

    private:
        host_device_memory_table() = default;

    public:
        optional<span_b> find_host_span(span_cb device_data) const {
            for (auto& [device_region, host_region] : *this) {
                if (device_data.data() >= device_region.data() and device_data.data() < device_region.data() + device_region.size()) {
                    auto offset = device_data.data() - device_region.data();
                    return host_region.subspan(offset, device_data.size());
                }
            }
        }

    };

} // namespace detail


    optional<result<span_b>> device_convert(bytes_and_device bad, emu::dlpack::device_type_t requested_device_type) {
        if (bad.device.device_type == device_type_t::kDLCPU and requested_device_type == device_type_t::kDLCUDA) {
            auto v_ptr = const_cast<void*>(reinterpret_cast<const void*>(bad.region.data()));

            namespace cm = ::cuda::memory;

            try{
                auto type = cm::type_of(v_ptr);

                if (type == cm::type_t::non_cuda)
                    cm::host::register_(v_ptr, bad.region.size());

                auto pointer_descriptor = cm::pointer::wrap(v_ptr);

                auto device_ptr = reinterpret_cast<byte*>(pointer_descriptor.get_for_device());

                span_b device_region{device_ptr, bad.region.size()};

                detail::host_device_memory_table::instance().emplace(device_region, bad.region);

                auto offset = bad.data.data() - bad.region.data();

                return device_region.subspan(offset, bad.data.size());

            } catch (const ::cuda::runtime_error& e) {
                return emu::cuda::make_unexpected(e.code());
            }
        }

        return nullopt;
    }

    optional<span_b> find_host_span(span_cb device_data) {
        return detail::host_device_memory_table::instance().find_host_span(device_data);
    }

    optional<url> url_from_bytes(span_cb data) {
        return find_handle(data.data()).map([&](shm_handle handle) {
            return sardine::url(fmt::format("{}://{}/{}/{}", url_scheme, handle.name, handle.offset, data.size()));
        }).or_else([&]{
            return find_host_span(data).map([](span_cb host_data) {
                return sardine::detail::url_from_bytes(host_data, /*allow_local = */ true);
            });
        });
    }

    result<bytes_and_device> bytes_from_url(url_view url) {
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

        return bytes_and_device{
            .region=data,
            .data=data.subspan(offset, size),
            .device={
                .device_type=emu::dlpack::device_type_t::kDLCPU,
                .device_id=0
            }
        };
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


SARDINE_REGISTER_DEVICE_FINDER {
    return &sardine::region::cuda::device::device_convert;
}
