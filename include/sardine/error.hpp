#pragma once

#include <sardine/logger.hpp>

#include <emu/error.hpp>

namespace sardine
{

    /**
     * @brief The core error type for sardine.
     *
     */
    using emu::result;

    enum class errc
    {
        success = 0,

        not_implemented,

        manifest_no_scheme,
        manifest_invalid_scheme,

        host_manifest_invalid_kind,
        host_manifest_invalid_path,
        host_manifest_invalid_size,
        host_manifest_invalid_uuid,
        host_manifest_offset_overflow,
        host_manifest_size_overflow,

        // converter_not_found,

        // local_url_invalid_host,
        // local_url_invalid_path,

        // json_parse_reference,
        // json_no_conversion,
        // json_invalid_json,

        // url_resource_not_registered,
        // url_unknown_scheme,
        // url_param_not_found,

        mapper_rank_mismatch,
        mapper_not_strided,
        mapper_not_scalar,
        mapper_not_range,
        mapper_not_contiguous,
        mapper_missing_item_size,
        mapper_item_size_mismatch,
        mapper_incompatible_stride,
        mapper_const,

        // host_incompatible_shape,
        host_unknown_region,
        host_unknow_region_kind,
        host_non_local_region,
        host_size_mismatch,

        // cuda_module_not_build,
        // cuda_invalid_memory_type,
        // cuda_type_not_supported,
        // cuda_url_invalid_path,
        // cuda_url_offset_overflow,
        // cuda_url_size_overflow,

        managed_unknown_region,
        
        managed_manifest_invalid_path,
        managed_manifest_invalid_size,
        managed_manifest_invalid_entity,

        managed_char_ptr_invalid,

        // embedded_type_not_handled,
        // embedded_url_missing_json,

        // ring_missing_size,
        ring_manifest_missing_size,
        ring_manifest_missing_data,
        ring_manifest_missing_index,
        ring_manifest_missing_buffer_nb,
        ring_manifest_missing_policy,
        ring_manifest_missing_offset,
        ring_manifest_invalid_policy,
        ring_manifest_missing_stride,

        cache_max_attempts_exceeded,

        json_invalid_arity,

        

        // location_cuda_unsupported_source_memory,
        // location_cuda_device_region_not_registered,
        location_conversion_not_handle
        // location_could_get_device_pointer,

        // python_type_not_supported,

        // buffer_translator_not_found,
        // memory_translator_not_found
    };

    std::string_view describe(errc e);

    EMU_GENERATE_ERROR_INFRA(
        error_category,
        "sardine",
        errc,
        runtime_error,
        std::runtime_error,
        ev
    ) { return std::string(describe(static_cast<errc>(ev))); }

    /**
     * @brief Return a std::error_code from a sardine::errc
     *
     * @param e
     * @return std::error_code
     */
    std::error_code make_error_code( errc e );

    /**
     * @brief Utility function to easily exit from a function that return a expected type.
     *
     * @param e
     * @return tl::unexpected< std::error_code >
     */
    emu::unexpected< std::error_code > make_unexpected( errc e );

} // namespace sardine

template<>
struct std::is_error_code_enum< ::sardine::errc > : std::true_type { };
