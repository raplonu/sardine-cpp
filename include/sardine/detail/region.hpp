#pragma once

namespace sardine
{

    template<typename Location>
    struct region
    {
        using value_type = std::byte;
        using location_type = Location;

        value_type* ptr;
        std::size_t size;
        location_type location;

        region subregion(std::size_t offset, std::size_t size) const
        {
            if (offset + size > this->size)
                throw std::out_of_range("subregion out of range");

            return {ptr + offset, size, location};
        }
    };

} // namespace sardine
