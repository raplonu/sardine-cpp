#pragma once

#include <sardine/type.hpp>
#include <sardine/type/json.hpp>
#include <sardine/utility.hpp>
#include <sardine/region/managed/utility.hpp>
#include <sardine/region/host.hpp>
#include <sardine/mapping_descriptor/type_mapper.hpp>
#include <sardine/memory/factory.hpp>

#include <emu/utility.hpp>

#include <boost/uuid/uuid_io.hpp>
#include <boost/uuid/random_generator.hpp>

#include <fmt/format.h>

#include <optional>
#include <functional>
#include <string>
#include <stdexcept>

namespace sardine::region
{

namespace managed
{ 

    inline constexpr auto manifest_scheme = "managed";

namespace spe
{

    template<typename T>
    struct managed_adaptor;

} // namespace spe

} // namespace managed

    struct managed_t
    {
        using char_ptr_holder_t = managed::char_ptr_holder_t;

        std::shared_ptr<managed::shared_memory> shm_;
        std::string name_;

        managed_t(std::shared_ptr<managed::shared_memory> shm, std::string name)
            : shm_{std::move(shm)}
            , name_(std::move(name))
        {}

        managed_t(const managed_t& other) = default;
        managed_t& operator=(const managed_t& other) = default;

        managed_t(managed_t&& other) = default;
        managed_t& operator=(managed_t&& other) = default;

        ~managed_t() = default;

        template<typename T, typename... Args>
            requires (not emu::is_ref<T>)
        auto force_create(char_ptr_holder_t name, Args&&... args) -> decltype(auto) {
            return atomic_call([&] () -> decltype(auto) {
                destroy<T>(name); // no need to check if exist, destroy will do nothing if not exist.
                return create_unchecked<T>(name, EMU_FWD(args)...);
            });
        }

        template<typename T, typename... Args>
            requires (not emu::is_ref<T>)
        auto create(char_ptr_holder_t name, Args&&... args) -> decltype(auto) {
            return atomic_call([&] () -> decltype(auto) {
                if (!exist<T>(name))
                    return create_unchecked<T>(name, EMU_FWD(args)...);
                else
                    throw std::runtime_error(fmt::format("could not create {} of type {} in {}", name, emu::type_name<T>, name_));
            });
        }

        template<typename T>
        auto open(char_ptr_holder_t name) const -> decltype(auto) {
            return atomic_call([&] () -> decltype(auto) {
                if (exist<T>(name))
                    return open_unchecked<T>(name);
                else
                    throw std::runtime_error(fmt::format("could not open {} of type {} in {}", name, emu::type_name<T>, name_));
            });
        }

        template<typename T, typename... Args>
            requires (not emu::is_ref<T>)
        auto open_or_create(char_ptr_holder_t name, Args&&... args) -> decltype(auto) {
            return atomic_call([&] () -> decltype(auto) {
                if (exist<T>(name))
                    return open_unchecked<T>(name);
                else
                    return create_unchecked<T>(name, EMU_FWD(args)...);
            });
        }

        template<typename T>
        void set(char_ptr_holder_t name, T&& value) {
            open<emu::decay<T>>(name) = EMU_FWD(value);
        }

        template<typename T>
        bool type_check(char_ptr_holder_t name) const {
            // NOTE: no real type checking is performed yet — this always returns true.
            // boost::interprocess stores the entity under an erased name/size, and we have
            // not found a reliable way to recover the original type to compare against T.
            // Until then, opening an entity with the wrong T is undefined behaviour with no
            // diagnostic. This is a known limitation and is intentionally left unresolved for now.
            return true;
        }

        template<typename T>
            requires (not emu::is_ref<T>)
        bool exist(char_ptr_holder_t name) const {
            return managed::spe::managed_adaptor<T>::exist(*this, name);
        }

        template<typename T>
            requires (not emu::is_ref<T>)
        bool destroy(char_ptr_holder_t name) {
            return managed::spe::managed_adaptor<T>::destroy(*this, name);
        }

        template<typename T, typename... Args>
        auto create_unchecked(char_ptr_holder_t name, Args&&... args) -> decltype(auto) {
            return managed::spe::managed_adaptor<T>::create(*this, name, EMU_FWD(args)...);
        }

        template<typename T>
        auto open_unchecked(char_ptr_holder_t name) const -> decltype(auto) {
            auto& seg = segment_manager();
            auto [address, count] = seg.find<std::byte>(name);
            return managed::spe::managed_adaptor<T>::from_region(*this, span_b{reinterpret_cast<std::byte*>(address), count});
        }

        // template<typename T>
        // json::object manifest_of(T&& value) const {
        //     auto region = managed::spe::managed_adaptor<T>::region_of(value);
        //     auto offset = shm().get_handle_from_address(region.data());

        //     //TODO: check belongs_to_segment

        //     return json::object{
        //         {scheme_key, region::host::manifest_scheme},
        //         {data_key, {
        //             {region::host::path_key, name_},
        //             {region::host::kind_key, json::bj::value_from(region::host::ressource_kind::shm)},
        //             {region::host::offset_key, offset},
        //             {region::host::size_key, region.size()}
        //         }},
        //         {mapping_key, json::bj::value_from((type_mapper_from(value).mapping()))}
        //     };
        // }

        managed::shared_memory& shm() const;

        managed::segment_manager& segment_manager() const;

        managed::named_range named() const;

        cstring_view name() const {
            return name_;
        }

        container_b region() const {
            return container_b{b_ptr_of(shm_->get_address()), shm_->get_size(), emu::capsule(emu::copy(shm_))};
        }

    private:

        template<typename Fn>
        auto atomic_call(Fn fn) const -> decltype(auto) {
            using ret_type = decltype(fn());

            // atomic_func runs the callable synchronously and returns void, so we need a
            // box to ferry the result out. std::optional cannot hold a reference, so we
            // store reference returns as a reference_wrapper (which it accepts). The
            // lambda must be a named lvalue because atomic_func takes it by reference.
            using stored_t = std::conditional_t<
                std::is_reference_v<ret_type>,
                std::reference_wrapper<std::remove_reference_t<ret_type>>,
                ret_type>;

            std::optional<stored_t> result;
            auto l = [&]{ result.emplace(fn()); };
            shm().atomic_func(l);

            return static_cast<ret_type>(*result);
        }

    };

namespace managed
{


namespace spe
{
    template<typename T>
    struct default_managed_adaptor
    {

        template<typename... Args>
        static auto create(managed_t& shm, char_ptr_holder_t name, Args&&... args) -> decltype(auto) {
            auto& seg = shm.segment_manager();
            allocator<std::byte> alloc(&seg);

            return std::apply([&](auto&&... args) -> decltype(auto) {
                return *seg.construct<T>(name)(EMU_FWD(args)...);
            }, std::uses_allocator_construction_args<T>(alloc, EMU_FWD(args)...));
        }

        static auto exist(const managed_t& shm, char_ptr_holder_t name) -> bool {
            auto& seg = shm.segment_manager();
            return seg.find<T>(name).first != 0;
        }

        static auto destroy(managed_t& shm, char_ptr_holder_t name) -> bool {
            auto& seg = shm.segment_manager();
            return seg.destroy<T>(name);
        }

        static auto from_region(const managed_t&, span_b region) -> T&/* decltype(auto) */ {
            EMU_ASSERT_MSG(region.size() >= sizeof(T), "Region is too small to contain a value of type {}");
            //TODO: test alignment ?

            return *reinterpret_cast<T*>(region.data());
        }

        static auto region_of(const T& value) -> span_cb {
            return std::as_bytes(std::span{&value, 1});
        }

    };

    template< emu::cpts::span Span >
    struct default_managed_adaptor< Span >
    {
        // T may be const, span::value_type is not.
        using value_type = typename Span::value_type;

        template<typename... Args>
        static auto create(managed_t& shm, char_ptr_holder_t name, size_t count, Args&&... args) {
            auto& seg = shm.segment_manager();
            allocator<std::byte> alloc(&seg);

            //TODO: delegate create to managed_adaptor<value_type>

            return std::apply([&](auto&&... args) {
                return Span{seg.construct<value_type>(name)[count](EMU_FWD(args)...), count};
            }, std::uses_allocator_construction_args<value_type>(alloc, EMU_FWD(args)...));
        }

        static auto exist(const managed_t& shm, char_ptr_holder_t name) -> bool {
            auto& seg = shm.segment_manager();
            return seg.find<value_type>(name).first != 0;
        }

        static auto destroy(managed_t& shm, char_ptr_holder_t name) -> bool {
            auto& seg = shm.segment_manager();
            return seg.destroy<value_type>(name);
        }

        static auto from_region(const managed_t&, span_b region) -> Span {
            return emu::as_t<value_type>(region);
        }

        static auto region_of(Span value) -> span_cb {
            return std::as_bytes(value);
        }

    };

    template<emu::cpts::any_string_view StringView>
    struct default_managed_adaptor< StringView > : default_managed_adaptor< std::span<typename StringView::value_type> >
    {
        using base_t = default_managed_adaptor< std::span<typename StringView::value_type> >;

        using char_t = typename StringView::value_type;
        using traits_type = typename StringView::traits_type;

        static auto create(managed_t& shm, char_ptr_holder_t name, const char_t* str) {
            auto size = traits_type::length(str);

            auto& seg = shm.segment_manager();
            auto span_of_char = std::span{seg.construct<char_t>(name)[size](), size};

            traits_type::copy(span_of_char.data(), str, size);

            return StringView(span_of_char.begin(), span_of_char.end() );
        }

        static auto from_region(const managed_t& shm, span_b region) -> StringView {
            auto span_of_char = base_t::from_region(shm, region);

            //TODO: replace by range constructor when C++23
            return StringView(span_of_char.begin(), span_of_char.end() );
        }

        static auto region_of(const StringView& value) -> span_cb {
            return base_t::region_of(std::span(value)); // conversion from string_view to span.
        }

    };

    template<typename T>
    struct managed_adaptor : default_managed_adaptor<T>
    {};


} // namespace spe

    template<typename T>
    using return_type = boost::callable_traits::return_type_t<decltype(&managed_t::open<T>)>;

    managed_t open(std::string name);

    managed_t create(std::string name, size_t file_size);

    managed_t open_or_create(std::string name, size_t file_size);


namespace manifest
{
    inline json::object create_shm_data_manifest(
        string_view shm_name, char_ptr_owner entity_name,
        size_t shm_size, size_t entity_size,
        size_t offset = 0
    ) {
        return json::object{
            {path_key, shm_name},
            {entity_key, json::bj::value_from(entity_name)},
            {offset_key, offset},
            {shm_size_key, shm_size},
            {entity_size_key, entity_size}
        };
    }

} // namespace manifest

    /**
     * @brief Base class for managed::shm_issuer and managed::cache_issuer, 
     * 
     */
    struct pointer_issuer
    {
        virtual ~pointer_issuer() = default;

        virtual json::object make_pointer_impl() const = 0;

        template<typename... Args>
        json::object make_pointer(const Args&... args) const {
            return json::object{
                {ptr_key,  make_pointer_impl()},
                {args_key, json::array{ json::bj::value_from(args)... }},
            };
        }
    };

    struct issuer : memory::issuer, pointer_issuer
    {
        std::string shm_name;
        char_ptr_owner entity_name;
        size_t offset;
        size_t shm_size; // by default, create a shm of default_shm_size so there is so room for other data in the same shm.

        issuer(std::string shm_name, char_ptr_owner entity_name, size_t shm_size = default_shm_size, size_t offset = 0);

        json::object make_data_manifest(size_t entity_size) const override;

        std::string_view scheme() const override;

        json::object make_pointer_impl() const override;
    };

    struct pointer
    {   
        managed_t region;
        char_ptr_owner entity_name;

        template<typename T, typename... Args>
        auto open_or_create(Args&&... args) & -> std::pair<return_type<T>, managed_t> {
            return {region.open_or_create<T>(entity_name, EMU_FWD(args)...), region};
        }

        template<typename T, typename... Args>
        auto open_or_create(Args&&... args) && -> std::pair<return_type<T>, managed_t> {
            return {region.open_or_create<T>(entity_name, EMU_FWD(args)...), std::move(region)};
        }
    };

    json::result< pointer > tag_invoke( const json::try_value_to_tag< pointer >&, const json::value& jv);

} // namespace managed

} // namespace sardine::region
