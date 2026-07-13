#include <gtest/gtest.h>
#include <config.hpp>

#include <sardine/sardine.hpp>
#include <sardine/sequenced.hpp>
#include <sardine/region/host.hpp>
#include <sardine/buffer/ring.hpp>

using namespace sardine;

namespace
{

    // A box combines a producer and a consumer against the same sequenced
    // package. .value holds a local copy of the last consumer slot; send()
    // writes it into the producer slot (and advances), recv() copies the
    // consumer slot back into .value (advancing under check_next).
    TEST(Box, RingIntegerBoxRoundTrip)
    {
        constexpr auto shm_name = "Box.RingIntegerBoxRoundTrip";
        auto _ = sardine_test::shm_remover(shm_name);

        constexpr size_t ring_size = 4;
        sequenced::context ctx;

        auto host = region::host::open_or_create_shm<int>(shm_name, ring_size);
        host[0] = 10;
        host[1] = 11;
        host[2] = 12;
        host[3] = 13;

        auto ring_m = sardine::make_manifest<sequenced::view<int&>>(
            ring::ring_issuer(region::host::shm_issuer{shm_name},
                              ring_size, ring::next_policy::check_next));

        auto b_res = ctx.from_manifest<sequenced::box<int&>>(ring_m);
        ASSERT_TRUE(b_res) << "fail to open box: "
                           << fmt::to_string(emu::pretty(b_res.error()));

        auto b = b_res.value();

        // Box initialises its local value from the consumer's starting slot.
        EXPECT_EQ(b.value, 10);

        // Publish a new value: the producer starts one ahead of the consumer,
        // so send() writes into host[1] and advances the producer.
        b.value = 99;
        b.send(ctx);
        EXPECT_EQ(host[1], 99);

        // Consumer catches up: recv() advances (check_next sees a fresh slot)
        // and copies host[1] back into b.value. Clobbering .value first proves
        // recv() actually writes.
        b.value = 0;
        b.recv(ctx);
        EXPECT_EQ(b.value, 99);
    }

} // namespace
