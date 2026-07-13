#include <gtest/gtest.h>
#include <config.hpp>

#include <sardine/sardine.hpp>
#include <sardine/sequenced.hpp>
#include <sardine/region/host.hpp>
#include <sardine/buffer/ring.hpp>

using namespace sardine;

namespace
{

    TEST(ProducerConsumer, RingIntegerProCon)
    {
        constexpr auto shm_name = "ProducerConsumer.RingIntegerProCon";
        auto _ = sardine_test::shm_remover(shm_name);

        constexpr auto idx_shm_name = "ProducerConsumer.RingIntegerProCon.Idx";
        auto __ = sardine_test::shm_remover(idx_shm_name);

        const size_t ring_size = 4;

        sequenced::context ctx;

        auto host = region::host::open_or_create_shm<int>(shm_name, ring_size * 1);

        auto ring_m = sardine::make_manifest<sequenced::view<int&>>(ring::ring_issuer(region::host::shm_issuer{shm_name}, ring_size, ring::next_policy::check_next));

        auto p_res = ctx.from_manifest<sequenced::producer<int&>>(ring_m);
        auto c_res = ctx.from_manifest<sequenced::consumer<int&>>(ring_m);

        ASSERT_TRUE(p_res) << "fail to open from " << ring_m << "because " << fmt::to_string(emu::pretty(p_res.error()));
        ASSERT_TRUE(c_res) << "fail to open from " << ring_m << "because " << fmt::to_string(emu::pretty(c_res.error()));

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

} // namespace
