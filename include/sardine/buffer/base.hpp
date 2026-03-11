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

    template<typename T, typename Ctx>
    struct box : type_mapper< T >, buffer::storage<T>
    {
        static_assert(not emu::is_ptr<T>, "T must not be a pointer");
        static_assert(not emu::is_const<T>, "T must not be const");

        using mapper_t = type_mapper< T >;
        using storage_base = buffer::storage<T>;

        using mapper_t::make_manifest;

        buffer::package<Ctx> pkg;
        buffer::interface::producer<Ctx>* prod;
        buffer::interface::consumer<Ctx>* cons;

        box( mapper_t t_mapper, buffer::package<Ctx>&& pkg )
            : mapper_t(std::move(t_mapper))
            , storage_base(this->convert(pkg.consumer().bytes()))
            , pkg(std::move(pkg))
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

        static auto from_manifest(Ctx& ctx, const buffer::manifest& pkg_manifest) -> result<box> {
            auto pkg = EMU_UNWRAP(pkg_manifest.access<T>(ctx));
            auto type_mapper = EMU_UNWRAP(sardine::mapper_from_mapping<T>(pkg.mapping()));

            return box{ type_mapper, std::move(pkg) };
        }

        
    };

    template<typename T>
    struct view : type_mapper < T >
    {
        using mapper_t = type_mapper< T >;

        using mapper_t::make_manifest;
    };

    template <typename T, typename Ctx>
    struct producer : type_mapper< T >
    {
        using mapper_t = type_mapper< T >;

        buffer::package<Ctx> pkg;
        buffer::interface::producer<Ctx>* prod;

        using mapper_t::make_manifest;

        producer(mapper_t t_mapper, buffer::package<Ctx>&& pkg)
            : mapper_t(std::move(t_mapper))
            , pkg(std::move(pkg))
            , prod(&this->pkg.producer())
        {}

        auto view() const -> T {
            return this->convert(prod->bytes());
        }

        void send(Ctx& ctx) { prod->send(ctx); }
        void revert(Ctx& ctx) { prod->revert(ctx); }

        static auto from_manifest(Ctx& ctx, const buffer::manifest& pkg_manifest) -> result<producer>  {
            auto pkg = EMU_UNWRAP(pkg_manifest.access<T>(ctx));
            auto type_mapper = EMU_UNWRAP(sardine::mapper_from_mapping<T>(pkg.mapping()));

            return producer{ type_mapper, std::move(pkg) };
        }
    };

    template <typename T, typename Ctx>
    struct consumer : type_mapper< T >
    {
        using mapper_t = type_mapper< T >;

        buffer::package<Ctx> pkg;
        buffer::interface::consumer<Ctx>* cons;

        using mapper_t::make_manifest;

        consumer(mapper_t t_mapper, buffer::package<Ctx>&& pkg)
            : mapper_t(std::move(t_mapper))
            , pkg(std::move(pkg))
            , cons(&this->pkg.consumer())
        {}

        auto view() const -> T {
            return this->convert(cons->bytes());
        }

        void recv(Ctx& ctx) { cons->recv(ctx); }
        void revert(Ctx& ctx) { cons->revert(ctx); }

        static auto from_manifest(Ctx& ctx, const buffer::manifest& pkg_manifest) -> result<consumer>  {
            auto pkg = EMU_UNWRAP(pkg_manifest.access<T>(ctx));
            auto type_mapper = EMU_UNWRAP(sardine::mapper_from_mapping<T>(pkg.mapping()));

            return consumer{ type_mapper, std::move(pkg) };
        }

    };

} // namespace sardine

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
