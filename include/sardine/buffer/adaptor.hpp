#pragma once

#include <sardine/buffer/base.hpp>
#include <sardine/type/url.hpp>
#include <sardine/json.hpp>

#include <emu/mdspan.hpp>
#include <emu/info.hpp>

#include <fmt/format.h>

namespace sardine::buffer
{

namespace adaptor
{

    template <typename Ctx, typename Impl>
    struct producer : interface::producer<Ctx>
    {
        Impl impl;

        producer(Impl impl)
            : impl(std::move(impl))
        {}

        span_b view()         override { return impl.view(); }
        void   send(Ctx& ctx) override { impl.send(ctx);     }
        void   revert()       override { impl.revert();      }
    };

    template <typename Ctx, typename Impl>
    struct consumer : interface::consumer<Ctx>
    {
        Impl impl;

        consumer(Impl impl)
            : impl(std::move(impl))
        {}

        span_b view()         override { return impl.view(); }
        void   recv(Ctx& ctx) override { impl.recv(ctx);     }
        void   revert()       override { impl.revert();      }
    };

} // namespace adaptor

    template <typename Ctx, typename Impl>
    s_producer< Ctx > make_s_producer(Impl impl) {
        return std::make_shared< adaptor::producer<Ctx, Impl> >(std::move(impl));
    }

    template <typename Ctx, typename Impl>
    s_consumer< Ctx > make_s_consumer(Impl impl) {
        return std::make_shared< adaptor::consumer<Ctx, Impl> >(std::move(impl));
    }

    struct index
    {
        enum class next_policy
        {
            last,
            next
        };

        enum class usage
        {
            producer,
            consumer
        };

        box<std::size_t> global_index; // move to 2 values to but able to detect full vs empty.
        std::size_t local_index;
        std::size_t buffer_nb;
        std::size_t size;
        std::size_t offset;

        next_policy policy;

        std::size_t save_index;

        index(map_t parameter, usage u);

        // check if the next index is available
        bool has_next();

        void send();
        void recv();

        void revert_send();
        void revert_recv();

        span_b subspan(span_b span) {
            //TODO: adds size of element !!!!!
            return span.subspan(local_index * offset, size);
        }

    };

    inline auto format_as(index::next_policy p) {
        switch (p) {
            case index::next_policy::last : return "last";
            case index::next_policy::next : return "next";
        }
        EMU_UNREACHABLE;
    }

    template<typename Ctx, typename Impl>
    struct circular_producer
    {

        circular_producer(Impl impl, map_t parameter)
            : impl  (std::move(impl))
            , idx (parameter, index::usage::producer)
        {}

        Impl impl;
        index idx;

        span_b view() {
            return  idx.subspan(impl.view());
        }

        void send(Ctx& ctx) {
            // order does not matter here.
            idx.send();
            impl.send(ctx);
        }

        void revert() {
            idx.revert_send();
        }

    };

    template<typename Ctx, typename Impl>
    struct circular_consumer
    {

        circular_consumer(Impl impl, map_t parameter)
            : impl  (std::move(impl))
            , idx (parameter, index::usage::consumer)
        {}

        Impl impl;
        index idx;

        span_b view() {
            return idx.subspan(impl.view());
        }

        void recv(Ctx& ctx) {
            // order does not matter here.
            idx.recv();
            impl.recv(ctx);
        }

        void revert() {
            idx.revert_recv();
        }

    };

} // namespace sardine::buffer

JSONCONS_ENUM_TRAITS(sardine::buffer::index::next_policy, last, next)
