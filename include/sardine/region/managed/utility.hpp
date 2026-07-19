#pragma once

#include <sardine/config.hpp>
#include <sardine/type.hpp>
#include <sardine/type/json_fwd.hpp>

#include <boost/interprocess/managed_shared_memory.hpp>
#include <boost/interprocess/containers/vector.hpp>
#include <boost/interprocess/containers/string.hpp>
#include <boost/interprocess/containers/map.hpp>
#include <boost/container/stable_vector.hpp>
#include <boost/interprocess/containers/list.hpp>
#include <boost/interprocess/offset_ptr.hpp>
#include <boost/interprocess/smart_ptr/unique_ptr.hpp>

#include <fmt/format.h>

#include <ranges>

namespace sardine::region::managed
{


    inline constexpr auto path_key = "path";
    inline constexpr auto offset_key = "offset";
    inline constexpr auto shm_size_key = "size";
    inline constexpr auto entity_key = "entity";
    inline constexpr auto entity_size_key = "entity_size";
    inline constexpr auto ptr_key = "ptr";
    inline constexpr auto args_key = "args";

    inline constexpr size_t default_shm_size = 1024 * 1024; // 1MB

    namespace bi = boost::interprocess;

    using shared_memory = bi::managed_shared_memory;
    using segment_manager = bi::managed_shared_memory::segment_manager;

    using handle_t = shared_memory::handle_t;

    using bi::offset_ptr;

    template<typename T>
    using unique_ptr = typename bi::managed_unique_ptr<T, shared_memory>::type;

    // struct shared_memory_handle
    // {
    //     shared_memory handle;

    //     operator shared_memory&() {
    //         return handle;
    //     }

    //     operator const shared_memory&() const {
    //         return handle;
    //     }

    //     operator shared_memory&&() && {
    //         return std::move(handle);
    //     }
    // };

    using bi::anonymous_instance;
    using bi::unique_instance;

    using char_ptr_holder_t = segment_manager::char_ptr_holder_t;

    struct char_ptr_owner : public char_ptr_holder_t
    {
        using char_ptr_holder_t::char_ptr_holder_t;

        std::string buffer;
        
        char_ptr_owner(std::string name)
            : char_ptr_holder_t(anonymous_instance) // temporary initialization.
            , buffer(std::move(name))
        {
            // Because of short string optimization, we must assign the pointer after the move,
            // otherwise we might end up with a dangling pointer if the string is small enough
            // to be stored in the small buffer of std::string.
            char_ptr_holder_t::operator=(buffer.c_str());
        }

        char_ptr_owner(const char *name)
            : char_ptr_owner(std::string(name))
        {}

        char_ptr_owner(const char_ptr_owner& other)
            : char_ptr_holder_t(other.get())
            , buffer(other.buffer)
        {
            if (buffer.size() != 0)
                char_ptr_holder_t::operator=(buffer.c_str());
        }

        char_ptr_owner(char_ptr_owner&& other)
            : char_ptr_holder_t(other)
            , buffer(std::move(other.buffer))
        {
            if (buffer.size() != 0)
                char_ptr_holder_t::operator=(buffer.c_str());
        }

        char_ptr_owner& operator=(const char_ptr_owner& other) 
        {
            char_ptr_holder_t::operator=(other);
            buffer = other.buffer;
            if (buffer.size() != 0)
                char_ptr_holder_t::operator=(buffer.c_str());
            return *this;
        }
        
        char_ptr_owner& operator=(char_ptr_owner&& other) 
        {
            char_ptr_holder_t::operator=(other);
            buffer = std::move(other.buffer);
            if (buffer.size() != 0)
                char_ptr_holder_t::operator=(buffer.c_str());
            return *this;
        }
    };

    void tag_invoke( const json::value_from_tag&, json::value& jv, const char_ptr_owner& char_ptr);

    json::result< char_ptr_owner > tag_invoke( const json::try_value_to_tag< char_ptr_owner >&, const json::value& jv );

    using bi::bad_alloc;

    template <typename T>
    using allocator = bi::allocator<T, segment_manager>;

    using string = bi::basic_string<char, std::char_traits<char>, allocator<char>>;

    template <typename T>
    using vector = bi::vector<T, allocator<T>>;

    template <typename T>
    using stable_vector = boost::container::stable_vector<T, allocator<T>>;

    // We choose to differ from std::map and use std::less<> as default. This is because
    // we want to be able to use a different type as key than the one used in the map for lookup.
    // for instance if we want to use a string as key, we can use a string_view for lookup and avoid
    // unnecessary allocations on shm.
    template <typename Key, typename T, typename Compare = std::less<>>
    using map = bi::map<Key, T, Compare, allocator<std::pair<const Key, T>>>;

    template <typename T>
    using list = bi::list<T, allocator<T>>;


    struct named_range : public std::ranges::view_interface<named_range>
    {

        shared_memory* shm_;

        named_range(shared_memory* shm)
            : shm_{shm}
        {}

        auto begin() const {
            return shm_->named_begin();
        }

        auto end() const {
            return shm_->named_end();
        }

        auto size() const {
            return shm_->get_num_named_objects();
        }
    };

    using named_value_t = std::ranges::range_value_t<named_range>;

} // namespace sardine::region::managed

namespace EMU_BOOST_NAMESPACE::interprocess::ipcdetail
{

    template<typename CharT>
    const CharT* format_as(char_ptr_holder<CharT> name) {
        if (name.is_unique())
            return "<unique>";
        else if (name.is_anonymous())
            return "<anonymous>";
        else
            return name.get();
    }

} // namespace EMU_BOOST_NAMESPACE::interprocess::ipcdetail

template<typename CharT, typename Traits, typename Allocator>
struct fmt::formatter<EMU_BOOST_NAMESPACE::container::basic_string<CharT, Traits, Allocator>> : fmt::formatter<const CharT*> {
    template <typename FormatContext>
    auto format(EMU_BOOST_NAMESPACE::container::basic_string<CharT, Traits, Allocator> const &data, FormatContext &ctx) const {
        return fmt::formatter<const CharT*>::format(data.c_str(), ctx);
    }
};