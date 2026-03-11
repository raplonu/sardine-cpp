#include <sardine/region/managed/utility.hpp>

#include <sardine/type/json.hpp>

namespace sardine::region::managed
{

    void tag_invoke( const json::value_from_tag&, json::value& jv, const char_ptr_owner& char_ptr)
    {
        if (char_ptr.is_unique()) 
            jv = -1;
        else if (char_ptr.is_anonymous()) 
            jv = 0;
        else
            jv = json::bj::value_from(char_ptr.get());
    }

    json::result< char_ptr_owner > tag_invoke( const json::try_value_to_tag< char_ptr_owner >&, const json::value& jv )
    {
        if (auto* str = jv.if_string())
            return char_ptr_owner(std::string(str->c_str(), str->size()));
        else if (auto* num = jv.if_int64())
        {
            if (*num == -1)
                return char_ptr_owner{unique_instance};
            else if (*num == 0)
                return char_ptr_owner{anonymous_instance};
        }
        
        return make_error_code(sardine::errc::managed_char_ptr_invalid);
    }

} // namespace sardine::region::managed