#pragma once

#include <sardine/buffer/base.hpp>
#include <sardine/type/url.hpp>
#include <sardine/json.hpp>

#include <emu/mdspan.hpp>
#include <emu/info.hpp>

#include <fmt/format.h>

namespace sardine::buffer
{

namespace native
{

    template <typename Ctx>
    struct producer {
        span_b view_;

        void         send  (Ctx& ctx) {                                }
        void         revert(        ) {                                }
        span_b       view  (        ) { return view_;                  }
        sardine::url url   (        ) { return sardine::url_of(view_); }
    };

    template <typename Ctx>
    struct consumer {
        span_b view_;

        void         recv  (Ctx& ctx) {                                }
        void         revert(        ) {                                }
        span_b       view  (        ) { return view_;                  }
        sardine::url url   (        ) { return sardine::url_of(view_); }
    };

} // namespace native

namespace adaptor
{

    template <typename Ctx, typename Impl>
    struct producer : interface::producer<Ctx>
    {
        Impl impl;

        producer(Impl impl)
            : impl(std::move(impl))
        {}

        void         send  (Ctx& ctx) override { impl.send(ctx);     }
        void         revert(        ) override { impl.revert();      }
        span_b       view  (        ) override { return impl.view(); }
        sardine::url url   (        ) override { return impl.url();  }
    };

    template <typename Ctx, typename Impl>
    struct consumer : interface::consumer<Ctx>
    {
        Impl impl;

        consumer(Impl impl)
            : impl(std::move(impl))
        {}

        void         recv  (Ctx& ctx) override { impl.recv(ctx);     }
        void         revert(        ) override { impl.revert();      }
        span_b       view  (        ) override { return impl.view(); }
        sardine::url url   (        ) override { return impl.url();  }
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

    // template<typename Ctx, typename Impl>
    // struct circular_producer
    // {

    //     circular_producer(Impl impl, map_t parameter, std::size_t element_size)
    //         : impl  (std::move(impl))
    //         , idx (parameter, element_size)
    //     {
    //         // Set the index to the next position for writing.
    //         idx.incr_local();
    //     }

    //     Impl impl;
    //     index idx;

    //     span_b view() {
    //         return  idx.subspan(impl.view());
    //     }

    //     void send(Ctx& ctx) {
    //         // order does not matter here.
    //         idx.send();
    //         impl.send(ctx);
    //     }

    //     void revert() {
    //         idx.revert_send();
    //     }

    //     url_view url() {
    //         return impl.url();
    //     }

    // };

    // template<typename Ctx, typename Impl>
    // struct circular_consumer
    // {

    //     circular_consumer(Impl impl, map_t parameter, std::size_t element_size)
    //         : impl  (std::move(impl))
    //         , idx (parameter, element_size)
    //     {}

    //     Impl impl;
    //     index idx;

    //     span_b view() {
    //         return idx.subspan(impl.view());
    //     }

    //     void recv(Ctx& ctx) {
    //         // order does not matter here.
    //         idx.recv();
    //         impl.recv(ctx);
    //     }

    //     void revert() {
    //         idx.revert_recv();
    //     }

    //     url_view url() {
    //         return impl.url();
    //     }

    // };

} // namespace sardine::buffer

JSONCONS_ENUM_TRAITS(sardine::buffer::index::next_policy, last, next)
