#include <sardine/memory_converter.hpp>

#include <list>

namespace sardine
{

namespace registry
{
    using converter_list = std::list<converter_t>;

    converter_list& instance() {
        static converter_list list;
        return list;
    }

    void register_converter( converter_t converter ) {
        instance().push_back(std::move(converter));
    }

} // namespace registry

    result<memory::s_package> convert_bytes( memory::s_package input, const request_info& info )
    {
        if ( not info.requested_dt or *info.requested_dt == input->device().device_type )  // The device type match
                return input;

        for (auto& converter : registry::instance())
            // converter return optional. nullopt expresses it did nothing so we try with the next one.
            EMU_UNWRAP_RETURN_IF_TRUE(converter(input, info));

        return make_unexpected(errc::location_conversion_not_handle);
    }

} // namespace sardine
