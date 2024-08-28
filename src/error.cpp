#include <sardine/error.hpp>

namespace sardine
{

    std::error_category const& sardine_category() {
        static const error_category instance;
        return instance;
    }

    const char * error_category::name() const noexcept {
        return "sardine";
    }

    std::string error_category::message( int ev ) const {
        switch (static_cast<error>(ev)) {
            case error::success: return "success";

            case error::converter_not_found: return "no converter found for device type";

            case error::local_url_invalid_host: return "local url invalid host";
            case error::local_url_invalid_path: return "local url invalid path";

            case error::json_parse_reference: return "json parse reference";

            case error::url_resource_not_registered: return "resource not registered, cannot generate url";
            case error::url_unknown_scheme:          return "url unknown scheme";

            case error::view_mapper_rank_mismatch:  return "view_mapper rank mismatch";
            case error::view_mapper_not_scalar:     return "view_mapper not scalar";
            case error::view_mapper_not_range:      return "view_mapper not range";
            case error::view_mapper_not_contiguous: return "view_mapper not contiguous";

            case error::host_type_not_supported:  return "host type not supported";
            case error::host_url_invalid_path:    return "host url invalid path";
            case error::host_url_offset_overflow: return "host url offset overflow";
            case error::host_url_size_overflow:   return "host url size overflow";

            case error::cuda_type_not_supported:  return "cuda type not supported";
            case error::cuda_url_invalid_path:    return "cuda url invalid path";
            case error::cuda_url_offset_overflow: return "cuda url offset overflow";
            case error::cuda_url_size_overflow:   return "cuda url size overflow";

            case error::ring_missing_size:          return "ring missing size";
            case error::ring_url_missing_size:      return "ring url missing size";
            case error::ring_url_missing_data:      return "ring url missing data";
            case error::ring_url_missing_index:     return "ring url missing index";
            case error::ring_url_missing_buffer_nb: return "ring url missing buffer nb";
            case error::ring_url_missing_policy:    return "ring url missing policy";
            case error::ring_url_invalid_policy:    return "ring url invalid policy";

            case error::location_cuda_unsupported_source_memory: return "location cuda unsupported source memory";
            case error::location_cuda_device_region_not_registered: return "location cuda device region not registered";
        }
        return "unknown";
    }

    std::error_code make_ec( error e ) {
        return { static_cast<int>(e), sardine_category() };
    }

    emu::unexpected<std::error_code> make_unexpected( error e ) {
        return emu::unexpected<std::error_code>( make_ec(e) );
    }

    void throw_error( error e ) {
        // do not check for success. This function is called only when an error is detected.
        throw std::system_error( make_ec(e) );
    }
} // namespace sardine
