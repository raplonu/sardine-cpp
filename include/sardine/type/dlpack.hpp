#pragma once

#include <sardine/type/json_fwd.hpp>

#include <emu/detail/dlpack_types.hpp>

namespace sardine::dlpack
{

    using emu::dlpack::data_type_code_t;
    using emu::dlpack::device_t, emu::dlpack::device_type_t;
    using emu::dlpack::data_type_t, emu::dlpack::data_type_ext_t;
    using emu::dlpack::tensor_t;

    // identifiers from within device_t
    inline constexpr auto device_type_id = "device_type";
    inline constexpr auto device_id_id = "device_id";

    // identifiers from within data_type_t and data_type_ext_t
    inline constexpr auto data_type_code_id = "code";
    inline constexpr auto data_type_bits_id = "bits";
    inline constexpr auto data_type_lanes_id = "lanes";

} // namespace sardine::dlpack

namespace boost::json
{
    void tag_invoke( const value_from_tag&, value& jv, const sardine::dlpack::data_type_code_t& dtc);
    void tag_invoke( const value_from_tag&, value& jv, const sardine::dlpack::device_t& dt);
    void tag_invoke( const value_from_tag&, value& jv, const sardine::dlpack::device_type_t& dtc);
    void tag_invoke( const value_from_tag&, value& jv, const sardine::dlpack::data_type_t& dt);
    void tag_invoke( const value_from_tag&, value& jv, const sardine::dlpack::data_type_ext_t& dte);

    system::result< sardine::dlpack::data_type_code_t > tag_invoke(const try_value_to_tag< sardine::dlpack::data_type_code_t >&, const value& jv );
    system::result< sardine::dlpack::device_t > tag_invoke(const try_value_to_tag< sardine::dlpack::device_t >&, const value& jv );
    system::result< sardine::dlpack::device_type_t > tag_invoke(const try_value_to_tag< sardine::dlpack::device_type_t >&, const value& jv );
    system::result< sardine::dlpack::data_type_t > tag_invoke(const try_value_to_tag< sardine::dlpack::data_type_t >&, const value& jv );
    system::result< sardine::dlpack::data_type_ext_t > tag_invoke(const try_value_to_tag< sardine::dlpack::data_type_ext_t >&, const value& jv );

} // namespace boost::json
