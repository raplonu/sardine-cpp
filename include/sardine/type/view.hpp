#pragma once

#include <sardine/type/url.hpp>

#include <span>
#include <atomic>

namespace sardine
{

    struct CircularBufferHandle
    {
        url buffer_url;

        std::atomic<std::size_t> index;

        std::size_t buffer_nb;
        std::size_t buffer_size;
        std::size_t buffer_padding;
    };

    template<typename T>
    struct CircularBuffer
    {
        T* base_ptr;

        std::atomic<std::size_t>* global_index;
        std::size_t local_index;

        std::size_t buffer_nb;
        std::size_t buffer_size;
        std::size_t buffer_padding;

        std::span<T> view()
        {
            return {base_ptr + (local_index * buffer_padding), buffer_size};
        }

        void commit() {
            local_index = (local_index + 1) % buffer_nb;
        }

        void push() {
            global_index->store(local_index, std::memory_order_release);
        }

        void pull() {
            local_index = global_index->load(std::memory_order_acquire);
        }


    };



} // namespace sardine
