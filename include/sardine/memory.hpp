#pragma once

#include <sardine/memory/factory.hpp>
#include <sardine/memory/package.hpp>
#include <sardine/mapping_descriptor/default_mapping.hpp>
#include <sardine/mapping_descriptor/type_mapper.hpp>
#include <sardine/claim_info.hpp>

#include <emu/concepts.hpp>
#include <emu/dlpack.hpp>

#include <functional>
#include <type_traits>

namespace sardine
{

namespace memory
{

    // Explicit opt-in for memory-backed manifest resolution. Plain T falls into
    // the JSON mapper; memory::request<T> selects the memory specialization.
    // Lvalue-reference T is stored as std::reference_wrapper so the wrapper
    // stays a value type — required for result<request<T&>> to be storable.
    template<typename T>
    struct request
    {
        using value_type = T;

        using storage_type = std::conditional_t<
            std::is_lvalue_reference_v<T>,
            std::reference_wrapper<std::remove_reference_t<T>>,
            T
        >;

        storage_type value;
    };

} // namespace memory

namespace spe
{

    template<typename T>
    struct default_manifest_mapper<memory::request<T>>
    {
        template<cpts::pointer_or_reference TT = T, typename ValueType = emu::rm_ptr<emu::rm_ref<TT>>>
        static auto make_manifest(const memory::issuer& issuer, size_t offset = 0, bool is_const = emu::is_const<ValueType>)
        {
            return json::value(issuer.make_manifest(make_mapping_descriptor<ValueType>(/* extents = */ {}, /* strides = */ {}, offset, is_const)));
        }

        template<emu::cpts::contiguous_sized_range TT = T, typename ValueType = emu::tensor_traits<TT>::value_type>
        static auto make_manifest(const memory::issuer& issuer, size_t size, size_t offset = 0, bool is_const = emu::is_const<ValueType>)
        {
            return json::value(issuer.make_manifest(make_mapping_descriptor<ValueType>(/* extents = */ {size}, /* strides = */ {}, offset, is_const)));
        }

        template<emu::cpts::mdspan TT = T, typename ValueType = emu::tensor_traits<TT>::value_type, typename MappingType = emu::tensor_traits<TT>::mapping_type>
        static auto make_manifest(const memory::issuer& issuer, const MappingType& mapping, size_t offset = 0)
        {
            auto t_mapper = type_mapper<TT>(mapping, offset);
            return json::value(issuer.make_manifest(t_mapper.mapping()));
        }

        template<cpts::context Ctx>
        static auto from_manifest(Ctx& ctx, const json::value& jv) -> result<memory::request<T>> {
            const auto manifest = SARDINE_JSON_UNWRAP(jv.try_as_object());

            using type = T;

            const auto info = make_claim_info<type>(ctx);

            auto pkg = EMU_UNWRAP( memory::package::from_manifest(manifest, info) );
            auto mapping = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO(manifest, mapping_key, default_mapping_descriptor);

            auto mapper = EMU_UNWRAP(sardine::mapper_from_mapping< type >(mapping));

            decltype(auto) val = std::move(mapper).convert(pkg.bytes());

            ctx.keep_alive(std::move(pkg));

            return memory::request<T>{ val };
        }
    };

} // namespace spe

} // namespace sardine
