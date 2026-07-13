#pragma once

// #include <sardine/type.hpp>
// #include <sardine/context.hpp>
// #include <sardine/mapper.hpp>
// #include <sardine/mapper/base.hpp>
#include <sardine/buffer/utility.hpp>
#include <sardine/mapping_descriptor/type_mapper.hpp>
#include <sardine/buffer/request.hpp>

#include <sardine/buffer/interface.hpp>
#include <sardine/buffer/interface.hpp>
#include <sardine/type/json_fwd.hpp>

#include <emu/type_traits.hpp>

namespace sardine
{

    template<typename T>
    struct view : type_mapper < T >
    {
        using mapper_t = type_mapper< T >;
        using value_type = typename mapper_t::type;
    };

    template <typename T, typename Ctx>
    struct producer : type_mapper< T >
    {
        using mapper_t = type_mapper< T >;
        using value_type = typename mapper_t::type;
        using context_type = Ctx;

        buffer::interface::producer<Ctx>* prod;

        producer(mapper_t t_mapper, buffer::package<Ctx>& pkg)
            : mapper_t(std::move(t_mapper))
            , prod(&pkg.producer())
        {}

        auto view() const -> T {
            return this->convert(prod->bytes());
        }

        void send(Ctx& ctx) { prod->send(ctx); }
        void revert(Ctx& ctx) { prod->revert(ctx); }

        // static auto from_manifest(Ctx& ctx, const buffer::manifest& pkg_manifest) -> result<producer>  {
        //     auto pkg = EMU_UNWRAP(pkg_manifest.access<T>(ctx));
        //     auto type_mapper = EMU_UNWRAP(sardine::mapper_from_mapping<T>(pkg.mapping()));

        //     return producer{ type_mapper, std::move(pkg) };
        // }
    };

    template <typename T, typename Ctx>
    struct consumer : type_mapper< T >
    {
        using mapper_t = type_mapper< T >;
        using value_type = typename mapper_t::type;
        using context_type = Ctx;

        buffer::interface::consumer<Ctx>* cons;

        consumer(mapper_t t_mapper, buffer::package<Ctx>& pkg)
            : mapper_t(std::move(t_mapper))
            , cons(&pkg.consumer())
        {}

        auto view() const -> T {
            return this->convert(cons->bytes());
        }

        void recv(Ctx& ctx) { cons->recv(ctx); }
        void revert(Ctx& ctx) { cons->revert(ctx); }

        // static auto from_manifest(Ctx& ctx, const buffer::manifest& pkg_manifest) -> result<consumer>  {
        //     auto pkg = EMU_UNWRAP(pkg_manifest.access<T>(ctx));
        //     auto type_mapper = EMU_UNWRAP(sardine::mapper_from_mapping<T>(pkg.mapping()));

        //     return consumer{ type_mapper, std::move(pkg) };
        // }

    };

    template<typename T, typename Ctx>
    struct box : type_mapper< T >, buffer::storage<T>
    {
        static_assert(not emu::is_ptr<T>, "T must not be a pointer");
        static_assert(not emu::is_const<T>, "T must not be const");

        using mapper_t = type_mapper< T >;
        using value_type = typename mapper_t::type;
        using context_type = Ctx;
        using storage_base = buffer::storage<T>;

        buffer::interface::producer<Ctx>* prod;
        buffer::interface::consumer<Ctx>* cons;

        box( mapper_t t_mapper, buffer::package<Ctx>& pkg )
            : mapper_t(std::move(t_mapper))
            , storage_base(this->convert(pkg.consumer().bytes()))
            , prod(&pkg.producer())
            , cons(&pkg.consumer())
        {}

        void send(Ctx& ctx) {
            // TODO: move the copy out of the accessor and add the Ctx as a parameter.
            buffer::copy(this->value, this->convert(prod->bytes()), ctx);
            prod->send(ctx);
        }
        void recv(Ctx& ctx) {
            cons->recv(ctx);
            // this is bad… maybe let the package do the copy?
            //
            buffer::copy(this->convert(cons->bytes()), this->value, ctx);
        }

        void revert(Ctx& ctx) {
            prod->revert(ctx);
            cons->revert(ctx);
        }

        // static auto from_manifest(Ctx& ctx, const buffer::manifest& pkg_manifest) -> result<box> {
        //     auto pkg = EMU_UNWRAP(pkg_manifest.access<T>(ctx));
        //     auto type_mapper = EMU_UNWRAP(sardine::mapper_from_mapping<T>(pkg.mapping()));

        //     return box{ type_mapper, std::move(pkg) };
        // }

    };

namespace cpts
{

    // Types that wrap a buffer::package<Ctx> — producer sends into it,
    // consumer reads from it, box does both. They are reader-side only:
    // they cannot be created from user data, only resolved from a manifest
    // once the underlying package has been claimed.
    template<typename T>
    concept packaged = emu::cpts::specialization_of<T, producer>
                    or emu::cpts::specialization_of<T, consumer>
                    or emu::cpts::specialization_of<T, box>;

} // namespace cpts

namespace spe
{

    // view<T> is the maker counterpart to producer/consumer/box: it carries
    // no package, only a mapping description, so it can synthesise a
    // manifest that those reader-side types later resolve. The overloads
    // mirror memory::request<T>'s maker but drive a buffer::issuer rather
    // than a memory::issuer (any sequenced/ring issuer derives from it).
    template<typename T>
    struct default_manifest_maker<view<T>>
    {
        template<cpts::pointer_or_reference TT = T, typename ValueType = emu::rm_ptr<emu::rm_ref<TT>>>
        static auto make_manifest(const buffer::issuer& issuer, size_t offset = 0, bool is_const = emu::is_const<ValueType>)
        {
            return json::value(issuer.make_manifest(make_mapping_descriptor<ValueType>(/* extents = */ {}, /* strides = */ {}, offset, is_const)));
        }

        template<emu::cpts::contiguous_sized_range TT = T, typename ValueType = emu::tensor_traits<TT>::value_type>
        static auto make_manifest(const buffer::issuer& issuer, size_t size, size_t offset = 0, bool is_const = emu::is_const<ValueType>)
        {
            return json::value(issuer.make_manifest(make_mapping_descriptor<ValueType>(/* extents = */ {size}, /* strides = */ {}, offset, is_const)));
        }

        template<emu::cpts::mdspan TT = T, typename ValueType = emu::tensor_traits<TT>::value_type, typename MappingType = emu::tensor_traits<TT>::mapping_type>
        static auto make_manifest(const buffer::issuer& issuer, const MappingType& mapping, size_t offset = 0)
        {
            auto t_mapper = type_mapper<TT>(mapping, offset);
            return json::value(issuer.make_manifest(t_mapper.mapping()));
        }
    };

    template<cpts::packaged T>
    struct default_manifest_reader<T>
    {
        using context_type = typename T::context_type;
        using value_type = typename T::value_type;
        using package_type = buffer::package<context_type>;

        // Packaged types (producer/consumer/box) require their exact context.
        using minimal_context_type = context_type;

        //TODO: check if ctx needs to be templatized.
        static auto from_manifest(context_type& ctx, const json::value& jv) -> result<T> {
            const auto manifest = SARDINE_JSON_UNWRAP(jv.try_as_object());

            using type = T;

            const auto info = make_claim_info<type>(ctx);

            auto pkg = EMU_UNWRAP( package_type::from_manifest(ctx, manifest, info) );

            // The package already carries its mapping descriptor. Read it from
            // there rather than the manifest, so we don't couple to whether a
            // given buffer scheme stores mapping at the top level or nested
            // inside its data payload (ring puts it under data).
            auto mapper = EMU_UNWRAP(sardine::mapper_from_mapping< value_type >(pkg.mapping()));

            auto result = T{ std::move(mapper), pkg };

            ctx.keep_alive(std::move(pkg));

            return std::move(result);
        }
    };

} // namespace spe

} // namespace sardine

template<typename T, typename Ctx, typename CharT>
struct fmt::formatter<sardine::producer<T, Ctx>, CharT> {

    constexpr auto parse(format_parse_context& ctx) {
        return ctx.begin();
    }

    template<typename FormatContext>
    auto format(const sardine::producer<T, Ctx>& value, FormatContext& ctx) {
        return fmt::format_to(ctx.out(), "producer({})", emu::info(value.view()));
    }
};

template<typename T, typename Ctx, typename CharT>
struct fmt::formatter<sardine::consumer<T, Ctx>, CharT> {

    constexpr auto parse(format_parse_context& ctx) {
        return ctx.begin();
    }

    template<typename FormatContext>
    auto format(const sardine::consumer<T, Ctx>& value, FormatContext& ctx) {
        return fmt::format_to(ctx.out(), "consumer({})", emu::info(value.view()));
    }
};

template<typename T, typename Ctx, typename CharT>
struct fmt::formatter<sardine::box<T, Ctx>, CharT> {

    constexpr auto parse(format_parse_context& ctx) {
        return ctx.begin();
    }

    template<typename FormatContext>
    auto format(const sardine::box<T, Ctx>& box, FormatContext& ctx) {
        return fmt::format_to(ctx.out(), "value({})", emu::info(box.value));
    }
};
