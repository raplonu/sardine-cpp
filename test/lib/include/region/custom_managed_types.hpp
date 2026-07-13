#pragma once

#include <sardine/region/managed.hpp>

namespace sardine_test
{
    // A handle to a single int stored by name in a managed segment.
    // Wrapping the backing int in a struct demonstrates a managed_adaptor that
    // stores one type in the segment but exposes a different public interface.
    struct NamedCounter
    {
        int* ptr = nullptr;

        int  get() const { return *ptr; }
        void set(int v)  { *ptr = v;   }
        void inc()       { ++(*ptr);   }
    };

    // A pair of floats stored as a contiguous float[2] array in a managed segment.
    // Demonstrates a managed_adaptor that constructs an array (not a single object).
    struct FloatPair
    {
        float* data = nullptr;  // points to float[2] inside the segment

        float first()  const { return data[0]; }
        float second() const { return data[1]; }
    };

} // namespace sardine_test

namespace sardine::region::managed::spe
{

    template<>
    struct managed_adaptor<sardine_test::NamedCounter>
        : default_managed_adaptor<sardine_test::NamedCounter>
    {
        using T = sardine_test::NamedCounter;

        static auto create(sardine::region::managed_t& shm, char_ptr_holder_t name, int initial = 0) -> T
        {
            auto& seg = shm.segment_manager();
            auto* p   = seg.construct<int>(name)(initial);
            return T{p};
        }

        static auto exist(const sardine::region::managed_t& shm, char_ptr_holder_t name) -> bool
        {
            return shm.segment_manager().find<int>(name).first != nullptr;
        }

        static auto destroy(sardine::region::managed_t& shm, char_ptr_holder_t name) -> bool
        {
            return shm.segment_manager().destroy<int>(name);
        }

        static auto from_region(const sardine::region::managed_t&, span_b region) -> T
        {
            return T{reinterpret_cast<int*>(region.data())};
        }

        static auto region_of(T value) -> span_cb
        {
            return std::as_bytes(std::span{value.ptr, 1});
        }
    };

    template<>
    struct managed_adaptor<sardine_test::FloatPair>
        : default_managed_adaptor<sardine_test::FloatPair>
    {
        using T = sardine_test::FloatPair;

        static auto create(sardine::region::managed_t& shm, char_ptr_holder_t name,
                           float a = 0.f, float b = 0.f) -> T
        {
            auto& seg = shm.segment_manager();
            auto* p   = seg.construct<float>(name)[2]();
            p[0] = a;
            p[1] = b;
            return T{p};
        }

        static auto exist(const sardine::region::managed_t& shm, char_ptr_holder_t name) -> bool
        {
            return shm.segment_manager().find<float>(name).first != nullptr;
        }

        static auto destroy(sardine::region::managed_t& shm, char_ptr_holder_t name) -> bool
        {
            return shm.segment_manager().destroy<float>(name);
        }

        static auto from_region(const sardine::region::managed_t&, span_b region) -> T
        {
            return T{reinterpret_cast<float*>(region.data())};
        }

        static auto region_of(T value) -> span_cb
        {
            return std::as_bytes(std::span{value.data, 2});
        }
    };

} // namespace sardine::region::managed::spe
