#pragma once

#include <sardine/type.hpp>

#include <emu/location_policy.hpp>
#include <emu/host/location_policy.hpp>

namespace sardine
{

    template<typename LocationPolicy>
    struct location_adaptor;

    template<>
    struct location_adaptor<emu::no_location_policy>
    {
        static optional<span_b> reverse_convert(span_b region) {
            return region;
        }

        location_adaptor(span_b base_region) {}

        constexpr span_b convert(span_b region) const noexcept {
            return region;
        }

    };

    template<typename LocationPolicy>
    result<location_adaptor<LocationPolicy>> make_location_adaptor(span_b base_region) {
        return location_adaptor<LocationPolicy>(base_region);
    }

    template<>
    struct location_adaptor<emu::host::location_policy>
    {
        // Same as above for now. But considere checking if
        static optional<span_b> reverse_convert(span_b region) {
            return region;
        }

        location_adaptor(span_b base_region) {}

        constexpr span_b convert(span_b region) const noexcept {
            return region;
        }

    };

    template<typename T>
    using location_adaptor_of = location_adaptor< emu::location_type_of<T> >;

} // namespace sardine
