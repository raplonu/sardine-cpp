#pragma once

#include <sardine/type.hpp>
#include <sardine/buffer/interface.hpp>
#include <sardine/buffer.hpp>
#include <sardine/claim_info.hpp>
#include <sardine/type/json_fwd.hpp>

namespace sardine::buffer::poly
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

    template<typename Ctx>
    struct producer
    {
        interface::producer<Ctx>* prod;

        producer(interface::producer<Ctx>& prod) : prod(&prod) {}

        span_b bytes() const { return prod->bytes(); }
        void send(Ctx& ctx) { prod->send(ctx); }
        void revert(Ctx& ctx) { prod->revert(ctx); }
    };

    template<typename Ctx>
    struct consumer
    {
        interface::consumer<Ctx>* cons;

        consumer(interface::consumer<Ctx>& cons) : cons(&cons) {}

        span_b bytes() const { return cons->bytes(); }
        void recv(Ctx& ctx) { cons->recv(ctx); }
        void revert(Ctx& ctx) { cons->revert(ctx); }
    };

    template<typename Ctx>
    struct package
    {
        s_package<Ctx> s_pkg;

        interface::producer<Ctx>& producer() {
            return s_pkg->producer();
        }

        interface::consumer<Ctx>& consumer() {
            return s_pkg->consumer();
        }

        const sardine::interface::mapping_descriptor& mapping() const {
            return s_pkg->mapping();
        }

        static result<package> from_manifest(Ctx& ctx, const json::object& manifest, const claim_info& info) {
            return manifest_to_buffer_package<Ctx>(ctx, manifest, info).map([](s_package<Ctx> s_pkg) {
                return package{.s_pkg = std::move(s_pkg)};
            });
        }
    };

    template<typename Ctx>
    struct traits
    {
        using context_type = Ctx;
        using package_type  = poly::package<Ctx>;
        using producer      = poly::producer<Ctx>;
        using consumer      = poly::consumer<Ctx>;
    };

} // namespace sardine::buffer::poly