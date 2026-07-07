#include <sardine/type/dlpack.hpp>
#include <sardine/type/json.hpp>

namespace boost::json
{

    void tag_invoke( const value_from_tag&, value& jv, const sardine::dlpack::data_type_code_t& dtc) {
        jv.emplace_string() = emu::dlpack::format_as(dtc);
    }

    void tag_invoke( const value_from_tag&, value& jv, const sardine::dlpack::device_t& dt) {
        auto& obj = jv.emplace_object();

        obj.emplace(sardine::dlpack::device_type_id, dt.device_type);
        obj.emplace(sardine::dlpack::device_id_id, dt.device_id);
    }

    void tag_invoke( const value_from_tag&, value& jv, const sardine::dlpack::device_type_t& dtc) {
        jv.emplace_string() = emu::dlpack::format_as(dtc);
    }

    void tag_invoke( const value_from_tag&, value& jv, const sardine::dlpack::data_type_t& dt) {
        auto& obj = jv.emplace_object();

        obj.emplace(sardine::dlpack::data_type_code_id, dt.code);
        obj.emplace(sardine::dlpack::data_type_bits_id, dt.bits);
        obj.emplace(sardine::dlpack::data_type_lanes_id, dt.lanes);
    }

    void tag_invoke( const value_from_tag&, value& jv, const sardine::dlpack::data_type_ext_t& dte) {
        auto& obj = jv.emplace_object();

        obj.emplace(sardine::dlpack::data_type_code_id, dte.code);
        obj.emplace(sardine::dlpack::data_type_bits_id, dte.bits);
        obj.emplace(sardine::dlpack::data_type_lanes_id, dte.lanes);
    }

    system::result< sardine::dlpack::data_type_code_t > tag_invoke(const try_value_to_tag< sardine::dlpack::data_type_code_t >&, const value& jv ) {
        const auto& str = EMU_UNWRAP(jv.try_as_string());

        return EMU_UNWRAP_OR_RETURN_ERROR( emu::dlpack::data_type_code_from_string(str) );
    }

    system::result< sardine::dlpack::device_t > tag_invoke(const try_value_to_tag< sardine::dlpack::device_t >&, const value& jv ) {
        const auto& obj = EMU_UNWRAP(jv.try_as_object());

        auto device_type = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_INTERNAL(obj, sardine::dlpack::device_type_id, sardine::dlpack::device_type_t);
        auto device_id   = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_INTERNAL(obj, sardine::dlpack::device_id_id  , int32_t                       );

        return sardine::dlpack::device_t{device_type, device_id};
    }

    system::result< sardine::dlpack::device_type_t > tag_invoke(const try_value_to_tag< sardine::dlpack::device_type_t >&, const value& jv ) {
        const auto& str = EMU_UNWRAP(jv.try_as_string());

        return EMU_UNWRAP_OR_RETURN_ERROR( emu::dlpack::device_type_from_string(str) );
    }

    system::result< sardine::dlpack::data_type_t > tag_invoke(const try_value_to_tag< sardine::dlpack::data_type_t >&, const value& jv ) {
        const auto& obj = EMU_UNWRAP(jv.try_as_object());

        auto code  = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_INTERNAL(obj, sardine::dlpack::data_type_code_id , uint8_t );
        auto bits  = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_INTERNAL(obj, sardine::dlpack::data_type_bits_id , uint8_t );
        auto lanes = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_INTERNAL(obj, sardine::dlpack::data_type_lanes_id, uint16_t);

        return sardine::dlpack::data_type_t{code, bits, lanes};
    }

    system::result< sardine::dlpack::data_type_ext_t > tag_invoke(const try_value_to_tag< sardine::dlpack::data_type_ext_t >&, const value& jv ) {
        const auto& obj = EMU_UNWRAP(jv.try_as_object());

        auto code  = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_INTERNAL(obj, sardine::dlpack::data_type_code_id , uint8_t );
        auto bits  = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_INTERNAL(obj, sardine::dlpack::data_type_bits_id , uint8_t );
        auto lanes = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_INTERNAL(obj, sardine::dlpack::data_type_lanes_id, uint16_t);

        return sardine::dlpack::data_type_ext_t{.code = code, .bits = bits, .lanes = lanes};
    }

} // namespace boost::json
