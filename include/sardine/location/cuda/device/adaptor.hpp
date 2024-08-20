#pragma once

#include <sardine/error.hpp>

#include <emu/cuda/device/location_policy.hpp>

#include <unordered_map>

namespace sardine
{

namespace detail
{

    using device_key = span_b;
    using host_value = span_b;

    struct region_table : std::unordered_map<device_key, host_value>
    {
        static region_table& instance() {
            static region_table reg;
            return reg;
        }

    private:

        region_table() = default;
        region_table(const region_table&) = delete;
        region_table(region_table&&) = delete;

        void register_(span_b host_span, span_b device_span) {
            this->emplace(device_span, host_span);
        }

    };

} // namespace detail

    template<>
    struct location_adaptor<emu::cuda::device::location_policy>
    {
        static optional<span_b> reverse_convert(span_b device_region) {
            auto& table = detail::region_table::instance();
            if (auto it = table.find(device_region); it != table.end()) {
                return it->second;
            }

            return nullopt;
        }

        const byte* source_start;
        span_b device_region;

        location_adaptor(const byte* source_start, span_b device_region)
            : source_start(source_start)
            , device_region(device_region)
        {}

        constexpr span_b convert(span_b region) const noexcept {
            // Return the corresponding device region of the source region.
            return device_region.subspan(region.data() - source_start, region.size());
        }

    };

    template<>
    result<location_adaptor<emu::cuda::device::location_policy>>
    make_location_adaptor<emu::cuda::device::location_policy>(span_b base_region) {
        auto memory_type = ::cuda::memory::type_of(source_region.data());

        span_b device_region;

        switch (memory_type) {
            case ::cuda::memory::type::device_:
            case ::cuda::memory::type::managed_:
                device_region = source_region;
                break;

            case  ::cuda::memory::type::non_cuda: // Non register host memory.
                //TODO: check to adds flags.
                ::cuda::memory::host::register_(source_region.data(), size);
                [[fallthrough]];
            case  ::cuda::memory::type::host_:
                auto pointer_desc = ::cuda::memory::pointer::wrap(static_cast<void*>(source_region.data()));
                device_region = (static_cast<byte*>(pointer_desc.get_for_device()), source_region.size());

                // Register the device region to the table.
                auto& table = detail::region_table::instance();
                table.register_(source_region, device_region);
            break;
        default:
            return make_unexpected(error::cuda_type_not_supported);
        }

        return {source_region.data(), device_region};
    }

} // namespace sardine
