#pragma once

// #include <sardine/type.hpp>
// #include <sardine/context.hpp>
// #include <sardine/mapper.hpp>
// #include <sardine/mapper/base.hpp>
#include <sardine/buffer/utility.hpp>
#include <sardine/mapping_descriptor/type_mapper.hpp>
#include <sardine/buffer/request.hpp>

#include <sardine/buffer/interface.hpp>
#include <sardine/buffer/package.hpp>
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

namespace detail
{

    // --- Endpoints & traits -----------------------------------------------
    //
    // An "endpoint" is a thin runtime handle over a buffer scheme: bytes() plus
    // send/recv and revert. A "traits" bundles the coherent set of types for one
    // buffering implementation — context_type, package_type, and the producer /
    // consumer endpoints — and is the second template parameter of the reader-
    // side producer/consumer/box wrappers. The reader drives resolution via
    // traits::package_type::from_manifest and reads mapping from the package, so
    // endpoints carry neither.
    //
    // poly:: is the polymorphic implementation (package_type = buffer::package,
    // resolved through the registry; endpoints forward through the interface).
    // ring:: is the concrete counterpart (see buffer/ring.hpp): same shape, so a
    // single traits type selects the whole producer/consumer/box triad.

    namespace poly
    {
        template<typename Ctx>
        struct producer
        {
            buffer::interface::producer<Ctx>* prod;

            producer(buffer::interface::producer<Ctx>& prod) : prod(&prod) {}

            span_b bytes() const { return prod->bytes(); }
            void send(Ctx& ctx) { prod->send(ctx); }
            void revert(Ctx& ctx) { prod->revert(ctx); }
        };

        template<typename Ctx>
        struct consumer
        {
            buffer::interface::consumer<Ctx>* cons;

            consumer(buffer::interface::consumer<Ctx>& cons) : cons(&cons) {}

            span_b bytes() const { return cons->bytes(); }
            void recv(Ctx& ctx) { cons->recv(ctx); }
            void revert(Ctx& ctx) { cons->revert(ctx); }
        };

        template<typename Ctx>
        struct traits
        {
            using context_type = Ctx;
            using package_type  = buffer::package<Ctx>;
            using producer      = poly::producer<Ctx>;
            using consumer      = poly::consumer<Ctx>;
        };
    } // namespace poly

    // --- Reader-side wrappers ---------------------------------------------

    template <typename T, typename Traits>
    struct producer : type_mapper< T >
    {
        using mapper_t = type_mapper< T >;
        using value_type = typename mapper_t::type;
        using traits_type = Traits;
        using context_type = typename Traits::context_type;
        using endpoint_type = typename Traits::producer;

        endpoint_type impl;

        producer(mapper_t t_mapper, endpoint_type impl)
            : mapper_t(std::move(t_mapper))
            , impl(std::move(impl))
        {}

        auto view() const -> T {
            return this->convert(impl.bytes());
        }

        void send(context_type& ctx) { impl.send(ctx); }
        void revert(context_type& ctx) { impl.revert(ctx); }
    };

    template <typename T, typename Traits>
    struct consumer : type_mapper< T >
    {
        using mapper_t = type_mapper< T >;
        using value_type = typename mapper_t::type;
        using traits_type = Traits;
        using context_type = typename Traits::context_type;
        using endpoint_type = typename Traits::consumer;

        endpoint_type impl;

        consumer(mapper_t t_mapper, endpoint_type impl)
            : mapper_t(std::move(t_mapper))
            , impl(std::move(impl))
        {}

        auto view() const -> T {
            return this->convert(impl.bytes());
        }

        void recv(context_type& ctx) { impl.recv(ctx); }
        void revert(context_type& ctx) { impl.revert(ctx); }
    };

    template<typename T, typename Traits>
    struct box : type_mapper< T >, buffer::storage<T>
    {
        static_assert(not emu::is_ptr<T>, "T must not be a pointer");
        static_assert(not emu::is_const<T>, "T must not be const");

        using mapper_t = type_mapper< T >;
        using value_type = typename mapper_t::type;
        using traits_type = Traits;
        using context_type = typename Traits::context_type;
        using producer_type = typename Traits::producer;
        using consumer_type = typename Traits::consumer;
        using storage_base = buffer::storage<T>;

        producer_type prod;
        consumer_type cons;

        box( mapper_t t_mapper, producer_type prod, consumer_type cons )
            : mapper_t(std::move(t_mapper))
            , storage_base(this->convert(cons.bytes()))
            , prod(std::move(prod))
            , cons(std::move(cons))
        {}

        void send(context_type& ctx) {
            // TODO: move the copy out of the accessor and add the Ctx as a parameter.
            buffer::copy(this->value, this->convert(prod.bytes()), ctx);
            prod.send(ctx);
        }
        void recv(context_type& ctx) {
            cons.recv(ctx);
            // this is bad… maybe let the package do the copy?
            //
            buffer::copy(this->convert(cons.bytes()), this->value, ctx);
        }

        void revert(context_type& ctx) {
            prod.revert(ctx);
            cons.revert(ctx);
        }
    };

} // namespace detail

namespace cpts
{

    // Types that wrap a buffer endpoint — producer sends into it, consumer
    // reads from it, box does both. They are reader-side only: they cannot be
    // created from user data, only resolved from a manifest once the underlying
    // endpoint has been claimed.
    template<typename T>
    concept packaged = emu::cpts::specialization_of<T, detail::producer>
                    or emu::cpts::specialization_of<T, detail::consumer>
                    or emu::cpts::specialization_of<T, detail::box>;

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

    // Packaged readers resolve the endpoint's package (poly: through the
    // registry; concrete: directly), read the mapping from that package, then
    // lift the endpoint out. `endpoint impl = pkg.producer()` copies a concrete
    // endpoint, or (for poly::) builds a pointer wrapper from the interface ref.
    // The package is kept alive in the context, so the endpoint stays valid.

    template<typename T, typename Traits>
    struct default_manifest_reader< detail::producer<T, Traits> >
    {
        using target = detail::producer<T, Traits>;
        using value_type = typename target::value_type;
        using package_type = typename Traits::package_type;

        // Packaged types require their exact context.
        using minimal_context_type = typename Traits::context_type;

        static auto from_manifest(minimal_context_type& ctx, const json::value& jv) -> result<target> {
            const auto manifest = SARDINE_JSON_UNWRAP(jv.try_as_object());

            const auto info = make_claim_info<target>(ctx);

            auto pkg = EMU_UNWRAP( package_type::from_manifest(ctx, manifest, info) );

            typename Traits::producer impl = pkg.producer();

            auto mapper = EMU_UNWRAP( sardine::mapper_from_mapping< value_type >(pkg.mapping()) );

            ctx.keep_alive(std::move(pkg));

            return target{ std::move(mapper), std::move(impl) };
        }
    };

    template<typename T, typename Traits>
    struct default_manifest_reader< detail::consumer<T, Traits> >
    {
        using target = detail::consumer<T, Traits>;
        using value_type = typename target::value_type;
        using package_type = typename Traits::package_type;

        using minimal_context_type = typename Traits::context_type;

        static auto from_manifest(minimal_context_type& ctx, const json::value& jv) -> result<target> {
            const auto manifest = SARDINE_JSON_UNWRAP(jv.try_as_object());

            const auto info = make_claim_info<target>(ctx);

            auto pkg = EMU_UNWRAP( package_type::from_manifest(ctx, manifest, info) );

            typename Traits::consumer impl = pkg.consumer();

            auto mapper = EMU_UNWRAP( sardine::mapper_from_mapping< value_type >(pkg.mapping()) );

            ctx.keep_alive(std::move(pkg));

            return target{ std::move(mapper), std::move(impl) };
        }
    };

    template<typename T, typename Traits>
    struct default_manifest_reader< detail::box<T, Traits> >
    {
        using target = detail::box<T, Traits>;
        using value_type = typename target::value_type;
        using package_type = typename Traits::package_type;

        using minimal_context_type = typename Traits::context_type;

        static auto from_manifest(minimal_context_type& ctx, const json::value& jv) -> result<target> {
            const auto manifest = SARDINE_JSON_UNWRAP(jv.try_as_object());

            const auto info = make_claim_info<target>(ctx);

            // Producer and consumer come from the same package, so they share
            // the index and coordinate as one endpoint pair.
            auto pkg = EMU_UNWRAP( package_type::from_manifest(ctx, manifest, info) );

            typename Traits::producer prod = pkg.producer();
            typename Traits::consumer cons = pkg.consumer();

            auto mapper = EMU_UNWRAP( sardine::mapper_from_mapping< value_type >(pkg.mapping()) );

            ctx.keep_alive(std::move(pkg));

            return target{ std::move(mapper), std::move(prod), std::move(cons) };
        }
    };

} // namespace spe

} // namespace sardine

template<typename T, typename Impl, typename CharT>
struct fmt::formatter<sardine::detail::producer<T, Impl>, CharT> {

    constexpr auto parse(format_parse_context& ctx) {
        return ctx.begin();
    }

    template<typename FormatContext>
    auto format(const sardine::detail::producer<T, Impl>& value, FormatContext& ctx) {
        return fmt::format_to(ctx.out(), "producer({})", emu::info(value.view()));
    }
};

template<typename T, typename Impl, typename CharT>
struct fmt::formatter<sardine::detail::consumer<T, Impl>, CharT> {

    constexpr auto parse(format_parse_context& ctx) {
        return ctx.begin();
    }

    template<typename FormatContext>
    auto format(const sardine::detail::consumer<T, Impl>& value, FormatContext& ctx) {
        return fmt::format_to(ctx.out(), "consumer({})", emu::info(value.view()));
    }
};

template<typename T, typename Traits, typename CharT>
struct fmt::formatter<sardine::detail::box<T, Traits>, CharT> {

    constexpr auto parse(format_parse_context& ctx) {
        return ctx.begin();
    }

    template<typename FormatContext>
    auto format(const sardine::detail::box<T, Traits>& box, FormatContext& ctx) {
        return fmt::format_to(ctx.out(), "value({})", emu::info(box.value));
    }
};
