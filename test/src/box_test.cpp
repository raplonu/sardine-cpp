#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <config.hpp>

#include <sardine/sequenced.hpp>
#include <sardine/region/host.hpp>
#include <sardine/manifest.hpp>

using namespace sardine;

namespace
{

    TEST(Box, ManagedIntegerBox)
    {
        auto data = region::host::open_or_create_shm<int>("box_test_shm", 1);
        auto& scalar = data[0];

        auto m = region::host::manifest::create_shm_manifest<int>(
            "box_test_shm"
        );

        auto maybe_box = sequenced::box<int&>::from_manifest(m);

        ASSERT_TRUE(maybe_box) << "Could not open manifest: " << maybe_box.error().message() << " with manifest: " << m;

        auto b = maybe_box.value();

        sequenced::context ctx;

        scalar = 42;

        b.recv(ctx);

        ASSERT_EQ(b.value, 42);

        scalar = 43;

        ASSERT_EQ(b.value, 42);

        b.recv(ctx);

        ASSERT_EQ(b.value, 43);

        b.value = 44;

        ASSERT_EQ(scalar, 43);

        b.send(ctx);

        ASSERT_EQ(scalar, 44);
    }

} // namespace
