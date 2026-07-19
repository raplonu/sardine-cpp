#include <gtest/gtest.h>
#include <config.hpp>

#include <sardine/region/managed.hpp>
#include <sardine/region/managed/tensor.hpp>

#include <emu/detail/dlpack_types.hpp>

#include <numeric>

using namespace sardine;
namespace managed = sardine::region::managed;
using managed::layout_order;

namespace
{
    // float32 DLDataType
    constexpr emu::dlpack::data_type_t f32{
        .code = static_cast<uint8_t>(emu::dlpack::data_type_code_t::kDLFloat), .bits = 32, .lanes = 1
    };

    std::array<int64_t, 2> extents_2x3{2, 3};

} // namespace

TEST(ManagedTensor, CreatePopulatesDescriptor)
{
    constexpr auto shm_name = "ManagedTensor.CreatePopulatesDescriptor";
    auto _ = sardine_test::shm_remover(shm_name);

    auto seg = managed::open_or_create(shm_name, 1024UL * 1024);

    auto t = seg.create<emu::dlpack::tensor_t>("arr", f32, std::span<const int64_t>(extents_2x3));

    EXPECT_EQ(t.ndim, 2);
    EXPECT_EQ(t.shape[0], 2);
    EXPECT_EQ(t.shape[1], 3);
    EXPECT_EQ(t.strides, nullptr);       // contiguous
    EXPECT_EQ(t.dtype.bits, 32);
    EXPECT_EQ(t.device.device_type, emu::dlpack::device_type_t::kDLCPU);
    EXPECT_NE(t.data, nullptr);
}

TEST(ManagedTensor, OpenAliasesSameData)
{
    constexpr auto shm_name = "ManagedTensor.OpenAliasesSameData";
    auto _ = sardine_test::shm_remover(shm_name);

    auto seg = managed::open_or_create(shm_name, 1024UL * 1024);

    auto t1 = seg.create<emu::dlpack::tensor_t>("arr", f32, std::span<const int64_t>(extents_2x3));
    auto* d1 = static_cast<float*>(t1.data);
    for (int i = 0; i < 6; ++i) d1[i] = static_cast<float>(i);

    // open via a second handle onto the same segment.
    auto seg2 = managed::open(shm_name);
    auto t2 = seg2.open<emu::dlpack::tensor_t>("arr");

    EXPECT_EQ(t2.data, t1.data);         // offset_ptr resolves to the same address in-process
    EXPECT_EQ(t2.ndim, 2);
    auto* d2 = static_cast<float*>(t2.data);
    for (int i = 0; i < 6; ++i) EXPECT_FLOAT_EQ(d2[i], static_cast<float>(i));
}

TEST(ManagedTensor, LayoutOrderIsStored)
{
    constexpr auto shm_name = "ManagedTensor.LayoutOrderIsStored";
    auto _ = sardine_test::shm_remover(shm_name);

    auto seg = managed::open_or_create(shm_name, 1024UL * 1024);

    seg.create<emu::dlpack::tensor_t>("c_arr", f32, std::span<const int64_t>(extents_2x3));
    seg.create<emu::dlpack::tensor_t>("f_arr", f32, std::span<const int64_t>(extents_2x3),
                                      layout_order::fortran);

    auto* c_hdr = seg.segment_manager().find<managed::shm_tensor>("c_arr").first;
    auto* f_hdr = seg.segment_manager().find<managed::shm_tensor>("f_arr").first;
    ASSERT_NE(c_hdr, nullptr);
    ASSERT_NE(f_hdr, nullptr);
    EXPECT_EQ(c_hdr->order, layout_order::c);
    EXPECT_EQ(f_hdr->order, layout_order::fortran);
}

TEST(ManagedTensor, ExistAndDestroy)
{
    constexpr auto shm_name = "ManagedTensor.ExistAndDestroy";
    auto _ = sardine_test::shm_remover(shm_name);

    auto seg = managed::open_or_create(shm_name, 1024UL * 1024);

    EXPECT_FALSE(seg.exist<emu::dlpack::tensor_t>("arr"));
    seg.create<emu::dlpack::tensor_t>("arr", f32, std::span<const int64_t>(extents_2x3));
    EXPECT_TRUE(seg.exist<emu::dlpack::tensor_t>("arr"));

    auto free_before = seg.shm().get_free_memory();
    EXPECT_TRUE(seg.destroy<emu::dlpack::tensor_t>("arr"));
    EXPECT_FALSE(seg.exist<emu::dlpack::tensor_t>("arr"));

    // destroy must release the payload block too (header + shape + data).
    EXPECT_GT(seg.shm().get_free_memory(), free_before);
}
