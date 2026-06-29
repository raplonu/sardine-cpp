#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <config.hpp>

#include <sardine/sequenced.hpp>
#include <sardine/region/host.hpp>
#include <sardine/region/managed.hpp>
#include <sardine/manifest.hpp>
#include <sardine/region/cache.hpp>

using namespace sardine;

namespace
{

    // TEST(Box, ManagedIntegerBox)
    // {
    //     constexpr auto shm_name = "Box.ManagedIntegerBox";

    //     auto _ = sardine_test::shm_remover(shm_name);
        
    //     auto m = sequenced::box<int&>::make_manifest(region::managed::shm_factory{shm_name, "me_box"});
        
    //     auto maybe_box = from_manifest<sequenced::box<int&>>(m);
        
    //     ASSERT_TRUE(maybe_box) << "Could not open manifest: " << maybe_box.error().message() << " with manifest: " << m;

    //     auto managed = region::managed::open(shm_name);
    //     auto& scalar = managed.open<int>("me_box");
        
    //     auto box = maybe_box.value();

    //     sequenced::context ctx;

    //     scalar = 42;

    //     box.recv(ctx);

    //     ASSERT_EQ(box.value, 42);

    //     scalar = 43;

    //     ASSERT_EQ(box.value, 42);

    //     box.recv(ctx);

    //     ASSERT_EQ(box.value, 43);

    //     box.value = 44;

    //     ASSERT_EQ(scalar, 43);

    //     box.send(ctx);

    //     ASSERT_EQ(scalar, 44);
    // }


    // TEST(Box, HostIntegerBox)
    // {
    //     constexpr auto shm_name = "Box.HostIntegerBox";

    //     auto _ = sardine_test::shm_remover(shm_name);
        
    //     auto m = sequenced::box<int&>::make_manifest(region::host::shm_factory{shm_name});
        
    //     auto maybe_box = sardine::from_manifest<sequenced::box<int&>>(m);
        
    //     ASSERT_TRUE(maybe_box) << "Could not open manifest: " << maybe_box.error().message() << " with manifest: " << m;

    //     auto data = region::host::open_or_create_shm<int>(shm_name, 1);
    //     auto& scalar = data[0];
        
    //     auto box = maybe_box.value();

    //     sequenced::context ctx;

    //     scalar = 42;

    //     box.recv(ctx);

    //     ASSERT_EQ(box.value, 42);

    //     scalar = 43;

    //     ASSERT_EQ(box.value, 42);

    //     box.recv(ctx);

    //     ASSERT_EQ(box.value, 43);

    //     box.value = 44;

    //     ASSERT_EQ(scalar, 43);

    //     box.send(ctx);

    //     ASSERT_EQ(scalar, 44);
    // }

    // TEST(Box, CacheBox)
    // {

    //     sardine::cache::clear();
        
    //     // We need to keep the factory alive to open the cache package later.
    //     auto factory = region::managed::cache_factory{};

    //     auto m = sequenced::box<int&>::make_manifest(factory);
        
    //     auto maybe_box = sardine::from_manifest<sequenced::box<int&>>(m);
        
    //     ASSERT_TRUE(maybe_box) << "Could not open manifest: " << maybe_box.error().message() << " with manifest: " << m;

    //     auto [scalar, managed] = cache::request<int>(factory.tag);
        
    //     auto box = maybe_box.value();

    //     sequenced::context ctx;

    //     scalar = 42;

    //     box.recv(ctx);

    //     ASSERT_EQ(box.value, 42);

    //     scalar = 43;

    //     ASSERT_EQ(box.value, 42);

    //     box.recv(ctx);

    //     ASSERT_EQ(box.value, 43);

    //     box.value = 44;

    //     ASSERT_EQ(scalar, 43);

    //     box.send(ctx);

    //     ASSERT_EQ(scalar, 44);
    // }

} // namespace
