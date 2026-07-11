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

        using mapper_t::make_manifest;
    };

    template <typename T, typename Ctx>
    struct producer : type_mapper< T >
    {
        using mapper_t = type_mapper< T >;
        using value_type = typename mapper_t::type;
        using context_type = Ctx;

        // buffer::package<Ctx> pkg;
        buffer::interface::producer<Ctx>* prod;

        producer(mapper_t t_mapper, buffer::package<Ctx>& pkg)
            : mapper_t(std::move(t_mapper))
            // , pkg(std::move(pkg))
            , prod(&this->pkg.producer())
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

        // buffer::package<Ctx> pkg;
        buffer::interface::consumer<Ctx>* cons;

        consumer(mapper_t t_mapper, buffer::package<Ctx>& pkg)
            : mapper_t(std::move(t_mapper))
            // , pkg(std::move(pkg))
            , cons(&this->pkg.consumer())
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

        // buffer::package<Ctx> pkg;
        buffer::interface::producer<Ctx>* prod;
        buffer::interface::consumer<Ctx>* cons;

        box( mapper_t t_mapper, buffer::package<Ctx>& pkg )
            : mapper_t(std::move(t_mapper))
            , storage_base(this->convert(pkg.consumer().bytes()))
            // , pkg(std::move(pkg))
            , prod(&this->pkg.producer())
            , cons(&this->pkg.consumer())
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
    // manifest that those reader-side types later resolve.
    template<typename T>
    struct default_manifest_maker<view<T>>
    {
        template<typename... Args>
        static auto make_manifest(Args&&... args) {
            return type_mapper<T>::make_manifest(EMU_FWD(args)...);
        }
    };

    template<cpts::packaged T>
    struct default_manifest_reader<T>
    {
        using context_type = typename T::context_type;
        using value_type = typename T::value_type;
        using package_type = buffer::package<context_type>;

        static auto from_manifest(context_type& ctx, const json::value& jv) -> result<T> {
            const auto manifest = SARDINE_JSON_UNWRAP(jv.try_as_object());

            using type = T;

            const auto info = make_claim_info<type>(ctx);

            auto pkg = EMU_UNWRAP( package_type::from_manifest(ctx, manifest, info) );
            auto mapping = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO(manifest, mapping_key, default_mapping_descriptor);

            auto mapper = EMU_UNWRAP(sardine::mapper_from_mapping< value_type >(mapping));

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
