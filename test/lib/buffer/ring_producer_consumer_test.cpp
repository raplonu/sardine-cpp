#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <config.hpp>

#include <sardine/sardine.hpp>
#include <sardine/sequenced.hpp>
#include <sardine/region/host.hpp>
#include <sardine/buffer/ring.hpp>

using namespace sardine;

namespace
{

    // Same behaviour as producer_consumer_test.cpp, but pinning the concrete
    // ring triad (ring::producer<T> = sequenced::detail::producer<T, ring::traits>)
    // instead of the polymorphic one: the user knows they want ring, so the reader
    // resolves ring::package directly, skipping the scheme registry and virtual
    // dispatch.

    // The concrete endpoints still require the sequenced context.
    static_assert(std::same_as<minimal_context_of<ring::producer<int&>>, sequenced::context>);
    static_assert(std::same_as<minimal_context_of<ring::consumer<int&>>, sequenced::context>);

    TEST(RingProducerConsumer, RingIntegerProCon)
    {
        constexpr auto shm_name = "RingProducerConsumer.RingIntegerProCon";
        auto _ = sardine_test::shm_remover(shm_name);

        constexpr auto idx_shm_name = "RingProducerConsumer.RingIntegerProCon.Idx";
        auto __ = sardine_test::shm_remover(idx_shm_name);

        const size_t ring_size = 4;

        sequenced::context ctx;

        auto ring_m = sardine::make_manifest<sequenced::view<int&>>(ring::ring_issuer(region::host::shm_issuer{shm_name}, ring_size, ring::next_policy::check_next));

        auto p_res = ctx.from_manifest<ring::producer<int&>>(ring_m);
        auto c_res = ctx.from_manifest<ring::consumer<int&>>(ring_m);

        ASSERT_TRUE(p_res) << "fail to open from " << ring_m << "because " << emu::pretty(p_res.error());
        ASSERT_TRUE(c_res) << "fail to open from " << ring_m << "because " << emu::pretty(c_res.error());

        // shm should already exist, so we open it.
        auto host = region::host::open_shm<int>(shm_name);

        auto p = p_res.value();
        auto c = c_res.value();

        host[0] = 0;
        host[1] = 1;
        host[2] = 2;
        host[3] = 3;

        // Producer start pointing to idx 0 + 1, value 1
        ASSERT_EQ(p.view(), 1);
        // Consumer start pointing to idx 0, value 0
        ASSERT_EQ(c.view(), 0);

        p.view() = 41; // Set value at idx 0 to 41
        p.send(ctx);

        // Now producer points to idx 2, value 2
        ASSERT_EQ(p.view(), 2);
        // Consumer still points to idx 0, value 0
        ASSERT_EQ(c.view(), 0);

        c.recv(ctx);

        // Producer still points to idx 2, value 2
        ASSERT_EQ(p.view(), 2);
        // Consumer now points to idx 1, value 41
        ASSERT_EQ(c.view(), 41);

        p.view() = 42;
        c.recv(ctx); // producer did not send, so consumer should not change

        ASSERT_EQ(p.view(), 42);
        ASSERT_EQ(c.view(), 41);

        p.send(ctx);
        c.recv(ctx);

        ASSERT_EQ(p.view(), 3);
        ASSERT_EQ(c.view(), 42);

        p.revert(ctx);
        c.revert(ctx);

        ASSERT_EQ(p.view(), 42);
        ASSERT_EQ(c.view(), 41);

    }

    TEST(RingProducerConsumer, RingSpanProCon)
    {
        constexpr auto shm_name = "RingProducerConsumer.RingSpanProCon";
        auto _ = sardine_test::shm_remover(shm_name);

        constexpr auto idx_shm_name = "RingProducerConsumer.RingSpanProCon.Idx";
        auto __ = sardine_test::shm_remover(idx_shm_name);

        constexpr size_t ring_size = 4;
        constexpr size_t span_size = 3;

        sequenced::context ctx;

        auto ring_m = sardine::make_manifest<sequenced::view<std::span<int>>>(
            ring::ring_issuer(region::host::shm_issuer{shm_name}, ring_size, ring::next_policy::check_next),
            span_size);

        auto p_res = ctx.from_manifest<ring::producer<std::span<int>>>(ring_m);
        auto c_res = ctx.from_manifest<ring::consumer<std::span<int>>>(ring_m);

        ASSERT_TRUE(p_res) << "fail to open from " << ring_m << " because " << emu::pretty(p_res.error());
        ASSERT_TRUE(c_res) << "fail to open from " << ring_m << " because " << emu::pretty(c_res.error());

        // shm should already exist, so we open it.
        auto host = region::host::open_shm<int>(shm_name);

        // slot i contains {i*10, i*10+1, i*10+2}
        for (size_t i = 0; i < ring_size; ++i)
            for (size_t j = 0; j < span_size; ++j)
                host[i * span_size + j] = static_cast<int>(i * 10 + j);

        auto p = p_res.value();
        auto c = c_res.value();

        // Producer starts at slot 1: {10, 11, 12}, consumer at slot 0: {0, 1, 2}
        ASSERT_THAT(p.view(), testing::ElementsAre(10, 11, 12));
        ASSERT_THAT(c.view(), testing::ElementsAre(0, 1, 2));

        std::ranges::fill(p.view(), 41);
        p.send(ctx);

        // Producer now at slot 2: {20, 21, 22}, consumer still at slot 0
        ASSERT_THAT(p.view(), testing::ElementsAre(20, 21, 22));
        ASSERT_THAT(c.view(), testing::ElementsAre(0, 1, 2));

        c.recv(ctx);

        // Consumer now at slot 1 (written by producer), producer unchanged
        ASSERT_THAT(c.view(), testing::ElementsAre(41, 41, 41));
        ASSERT_THAT(p.view(), testing::ElementsAre(20, 21, 22));

        p.revert(ctx);
        c.revert(ctx);

        // Both reverted: producer back to slot 1, consumer back to slot 0
        ASSERT_THAT(p.view(), testing::ElementsAre(41, 41, 41));
        ASSERT_THAT(c.view(), testing::ElementsAre(0, 1, 2));
    }

} // namespace
