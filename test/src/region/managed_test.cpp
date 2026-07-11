#include <gtest/gtest.h>
#include <config.hpp>
#include <region/custom_managed_types.hpp>

#include <sardine/sardine.hpp>
#include <sardine/region/managed.hpp>
#include <sardine/memory.hpp>
#include <sardine/utility.hpp>

using namespace sardine;
namespace managed = sardine::region::managed;

namespace
{

// ---------------------------------------------------------------------
// Segment lifetime: open / create / open_or_create
// ---------------------------------------------------------------------

TEST(ManagedRegion, CreateAndOpenShareSameSegment)
{
    constexpr auto shm_name = "ManagedRegion.CreateAndOpenShareSameSegment";
    auto _ = sardine_test::shm_remover(shm_name);

    auto seg1 = managed::create(shm_name, 1024UL * 1024);
    auto seg2 = managed::open(shm_name);

    EXPECT_EQ(&seg1.shm(), &seg2.shm());
}

TEST(ManagedRegion, OpenOrCreateIsIdempotent)
{
    constexpr auto shm_name = "ManagedRegion.OpenOrCreateIsIdempotent";
    auto _ = sardine_test::shm_remover(shm_name);

    auto a = managed::open_or_create(shm_name, 512UL * 1024);
    auto b = managed::open_or_create(shm_name, 512UL * 1024);

    EXPECT_EQ(&a.shm(), &b.shm());
    EXPECT_EQ(a.name(), b.name());
}

// ---------------------------------------------------------------------
// Entity lifecycle: exist, create, open, destroy
// ---------------------------------------------------------------------

TEST(ManagedRegion, ExistBeforeAndAfterCreate)
{
    constexpr auto shm_name = "ManagedRegion.ExistBeforeAndAfterCreate";
    auto _ = sardine_test::shm_remover(shm_name);

    auto seg = managed::open_or_create(shm_name, 512UL * 1024);

    EXPECT_FALSE(seg.exist<int>("x"));
    seg.force_create<int>("x", 0);
    EXPECT_TRUE(seg.exist<int>("x"));
}

TEST(ManagedRegion, EntityCreateThrowsIfExists)
{
    constexpr auto shm_name = "ManagedRegion.EntityCreateThrowsIfExists";
    auto _ = sardine_test::shm_remover(shm_name);

    auto seg = managed::open_or_create(shm_name, 512UL * 1024);
    seg.force_create<int>("x", 1);

    EXPECT_THROW(seg.create<int>("x", 2), std::runtime_error);
}

TEST(ManagedRegion, EntityOpenThrowsIfMissing)
{
    constexpr auto shm_name = "ManagedRegion.EntityOpenThrowsIfMissing";
    auto _ = sardine_test::shm_remover(shm_name);

    auto seg = managed::open_or_create(shm_name, 512UL * 1024);

    EXPECT_THROW(seg.open<int>("nonexistent"), std::runtime_error);
}

TEST(ManagedRegion, DestroyResetsExist)
{
    constexpr auto shm_name = "ManagedRegion.DestroyResetsExist";
    auto _ = sardine_test::shm_remover(shm_name);

    auto seg = managed::open_or_create(shm_name, 512UL * 1024);
    seg.force_create<int>("x", 42);
    ASSERT_TRUE(seg.exist<int>("x"));

    seg.destroy<int>("x");
    EXPECT_FALSE(seg.exist<int>("x"));
}

// ---------------------------------------------------------------------
// Region accessor
// ---------------------------------------------------------------------

TEST(ManagedRegion, RegionCoversSegment)
{
    constexpr auto shm_name = "ManagedRegion.RegionCoversSegment";
    auto _ = sardine_test::shm_remover(shm_name);

    constexpr size_t shm_size = 512UL * 1024;
    auto seg = managed::open_or_create(shm_name, shm_size);

    auto region = seg.region();
    EXPECT_GE(region.size(), shm_size);
    EXPECT_EQ(region.data(), reinterpret_cast<std::byte*>(seg.shm().get_address()));
}

// ---------------------------------------------------------------------
// Named range
// ---------------------------------------------------------------------

TEST(ManagedRegion, NamedRangeCountsCreatedObjects)
{
    constexpr auto shm_name = "ManagedRegion.NamedRangeCountsCreatedObjects";
    auto _ = sardine_test::shm_remover(shm_name);

    auto seg = managed::open_or_create(shm_name, 512UL * 1024);
    auto before = seg.named().size();

    seg.force_create<int>("alpha", 1);
    seg.force_create<int>("beta",  2);

    EXPECT_EQ(seg.named().size(), before + 2);
}

// ---------------------------------------------------------------------
// set() convenience
// ---------------------------------------------------------------------

TEST(ManagedRegion, SetUpdatesValueInPlace)
{
    constexpr auto shm_name = "ManagedRegion.SetUpdatesValueInPlace";
    auto _ = sardine_test::shm_remover(shm_name);

    auto seg = managed::open_or_create(shm_name, 512UL * 1024);
    const int& v = seg.force_create<int>("v", 0);

    seg.set<int>("v", 77);

    EXPECT_EQ(v, 77);
}

// ---------------------------------------------------------------------
// Custom type: NamedCounter
// ---------------------------------------------------------------------

TEST(ManagedRegionCustom, NamedCounterCreateAndOpen)
{
    constexpr auto shm_name = "ManagedRegionCustom.NamedCounterCreateAndOpen";
    auto _ = sardine_test::shm_remover(shm_name);

    auto seg = managed::open_or_create(shm_name, 512UL * 1024);

    auto h1 = seg.force_create<sardine_test::NamedCounter>("ctr", 10);
    ASSERT_EQ(h1.get(), 10);

    // open must alias the same backing int.
    auto h2 = seg.open<sardine_test::NamedCounter>("ctr");
    EXPECT_EQ(h2.ptr, h1.ptr);

    h2.set(99);
    EXPECT_EQ(h1.get(), 99);
}

TEST(ManagedRegionCustom, NamedCounterForceCreateOverwrites)
{
    constexpr auto shm_name = "ManagedRegionCustom.NamedCounterForceCreateOverwrites";
    auto _ = sardine_test::shm_remover(shm_name);

    auto seg = managed::open_or_create(shm_name, 512UL * 1024);

    seg.force_create<sardine_test::NamedCounter>("ctr", 1);
    auto h = seg.force_create<sardine_test::NamedCounter>("ctr", 42);

    EXPECT_EQ(h.get(), 42);
}

TEST(ManagedRegionCustom, NamedCounterOpenOrCreate)
{
    constexpr auto shm_name = "ManagedRegionCustom.NamedCounterOpenOrCreate";
    auto _ = sardine_test::shm_remover(shm_name);

    auto seg = managed::open_or_create(shm_name, 512UL * 1024);

    auto h1 = seg.open_or_create<sardine_test::NamedCounter>("ctr", 5);
    ASSERT_EQ(h1.get(), 5);
    h1.inc();

    // open_or_create must reuse the existing entity — the incremented value is visible.
    auto h2 = seg.open_or_create<sardine_test::NamedCounter>("ctr", 0);
    EXPECT_EQ(h2.ptr,  h1.ptr);
    EXPECT_EQ(h2.get(), 6);
}

// ---------------------------------------------------------------------
// managed::issuer
// ---------------------------------------------------------------------

TEST(ManagedIssuer, SchemeIsManaged)
{
    const sardine::region::managed::issuer iss{"shm_name", "entity_name"};
    EXPECT_EQ(iss.scheme(), managed::manifest_scheme);
}

TEST(ManagedIssuer, ManifestHasSchemeDataMapping)
{
    const sardine::region::managed::issuer iss{"shm_name", "entity_name"};
    auto manifest = iss.make_manifest(make_mapping_descriptor<int>());

    EXPECT_TRUE(manifest.contains(scheme_key));
    EXPECT_TRUE(manifest.contains(data_key));
    EXPECT_TRUE(manifest.contains(mapping_key));
    EXPECT_EQ(manifest.at(scheme_key).as_string(), managed::manifest_scheme);
}

TEST(ManagedIssuer, ScalarClaimRoundTrip)
{
    constexpr auto shm_name    = "ManagedIssuer.ScalarClaimRoundTrip";
    constexpr auto entity_name = "the_int";
    auto _ = sardine_test::shm_remover(shm_name);

    const sardine::region::managed::issuer iss{shm_name, entity_name};
    auto manifest = sardine::make_manifest<memory::request<int&>>(iss);

    auto ctx   = sardine::context{};
    auto claim = ctx.from_manifest<memory::request<int&>>(manifest);
    ASSERT_TRUE(claim) << "claim failed: " << fmt::to_string(emu::pretty(claim.error()));

    claim.value().value.get() = 42;
    EXPECT_EQ(claim.value().value.get(), 42);

    // Re-claiming the same manifest must alias the same backing memory.
    auto claim2 = ctx.from_manifest<memory::request<int&>>(manifest);
    ASSERT_TRUE(claim2) << "claim2 failed: " << fmt::to_string(emu::pretty(claim2.error()));

    EXPECT_EQ(&claim.value().value.get(), &claim2.value().value.get());
}

// ---------------------------------------------------------------------
// managed::pointer
// ---------------------------------------------------------------------

TEST(ManagedPointer, OpenOrCreateScalar)
{
    constexpr auto shm_name = "ManagedPointer.OpenOrCreateScalar";
    auto _ = sardine_test::shm_remover(shm_name);

    auto seg = managed::open_or_create(shm_name, 512UL * 1024);

    sardine::region::managed::pointer ptr{.region = seg, .entity_name = "v"};
    auto [val, handle] = ptr.open_or_create<int>(7);
    EXPECT_EQ(val, 7);

    // A second pointer to the same entity must reuse the existing value.
    sardine::region::managed::pointer ptr2{.region = seg, .entity_name = "v"};
    auto [val2, handle2] = ptr2.open_or_create<int>(99);
    EXPECT_EQ(val2, 7);
    EXPECT_EQ(&val, &val2);
}

} // namespace
