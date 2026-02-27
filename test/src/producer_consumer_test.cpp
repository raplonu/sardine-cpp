#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <config.hpp>

#include <sardine/manifest.hpp>
#include <sardine/sequenced.hpp>
#include <sardine/region/host.hpp>
#include <sardine/buffer/ring.hpp>

using namespace sardine;

namespace
{

    TEST(ProducerConsumer, HostIntegerProCon)
    {
        auto data = region::host::open_or_create_shm<int>("HostIntegerProConData", 1);
        auto& scalar = data[0];

        auto m = region::host::manifest::create_shm_manifest<int>(
            "HostIntegerProConData"
        );

        auto p_res = sequenced::producer<int&>::from_manifest(m);
        auto c_res = sequenced::consumer<int&>::from_manifest(m);

        ASSERT_TRUE(p_res) << "fail to open from " << m << "because " << p_res.error().message();
        ASSERT_TRUE(c_res) << "fail to open from " << m << "because " << c_res.error().message();

        scalar = 42;
        ASSERT_EQ(scalar, 42);

        auto p = p_res.value();
        auto c = c_res.value();

        ASSERT_EQ(p.view(), 42);
        ASSERT_EQ(c.view(), 42);

        p.view() = 43;

        ASSERT_EQ(p.view(), 43);
        ASSERT_EQ(c.view(), 43);

        c.view() = 44;

        ASSERT_EQ(p.view(), 44);
        ASSERT_EQ(c.view(), 44);

    }

    TEST(ProducerConsumer, RingIntegerProCon)
    {
        const size_t ring_size = 4;

        auto data_m = region::host::manifest::create_shm_manifest<int>(
            "RingIntegerProConData",
            {ring_size}
        );

        auto idx_m = ring::manifest::create_index_manifest(ring_size, ring::next_policy::check_next);

        auto ring_m = ring::manifest::create_manifest(
            data_m,
            manifest::create_mapping_manifest<int>(),
            idx_m,
            ring_size, 0, sizeof(int)
        );

        auto host = region::host::open_or_create_shm<int>("RingIntegerProConData", 1024).subcontainer(0, ring_size);

        auto p_res = sequenced::producer<int&>::from_manifest(ring_m);
        auto c_res = sequenced::consumer<int&>::from_manifest(ring_m);

        ASSERT_TRUE(p_res) << "fail to open from " << ring_m << "because " << fmt::to_string(emu::pretty(p_res.error()));
        ASSERT_TRUE(c_res) << "fail to open from " << ring_m << "because " << fmt::to_string(emu::pretty(c_res.error()));

        auto p = p_res.value();
        auto c = c_res.value();

        host[0] = 0;
        host[1] = 1;
        host[2] = 2;
        host[3] = 3;

        sequenced::context ctx;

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
