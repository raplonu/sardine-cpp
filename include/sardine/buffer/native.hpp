#pragma once

#include <sardine/buffer/interface.hpp>

namespace sardine::buffer::native
{


    template<typename Ctx>
    struct producer : buffer::interface::producer<Ctx>
    {
        span_b shm_data;

        producer(span_b shm_data)
            : shm_data(shm_data)
        {}

        void send(Ctx&) override {}
        void revert(Ctx&) override {}

        span_b bytes() const override { return shm_data; }

    };

    template<typename Ctx>
    struct consumer : buffer::interface::consumer<Ctx>
    {
        span_b shm_data;

        consumer(span_b shm_data)
            : shm_data(shm_data)
        {}

        void recv(Ctx&) {}
        void revert(Ctx&) {}

        span_b bytes() const override { return shm_data; }

    };

} // namespace sardine::buffer::native
