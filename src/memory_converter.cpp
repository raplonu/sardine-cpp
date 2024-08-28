#include <sardine/memory_converter.hpp>

#include <list>

namespace sardine
{
    using converter_list = std::list<converter_t>;

    converter_list& instance() {
        static converter_list list;
        return list;
    }

    void register_converter( converter_t converter ) {
        instance().push_back(converter);
    }

    result<span_b> convert_bytes( bytes_and_device result, emu::dlpack::device_type_t requested_device_type )
    {
        for (auto& converter : instance())
            EMU_DEREF_RETURN_IF_TRUE(converter(result, requested_device_type));

        return make_unexpected(error::cuda_type_not_supported);
    }


} // namespace sardine
