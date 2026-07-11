#include <gtest/gtest.h>
#include <region/custom_managed_types.hpp>

#include <sardine/region/cache.hpp>
#include <sardine/memory.hpp>
#include <sardine/utility.hpp>

using namespace sardine;

namespace
{

// ---------------------------------------------------------------------
// Basic allocation
// ---------------------------------------------------------------------

TEST(CacheRegion, RequestAnonScalar)
{
    auto [val, handle] = cache::request_anon<int>(55);
    EXPECT_EQ(val, 55);
}

TEST(CacheRegion, RequestWithTagIsIdempotent)
{
    auto tag = generate_uuid();

    auto [val1, h1] = cache::request<int>(tag, 10);
    val1 = 42;

    // Same tag must resolve to the same backing storage.
    auto [val2, h2] = cache::request<int>(tag, 99);
    EXPECT_EQ(&val1, &val2);
    EXPECT_EQ(val2,  42);
}

TEST(CacheRegion, RequestAnonAllocationsAreDistinct)
{
    auto [val1, h1] = cache::request_anon<int>(1);
    auto [val2, h2] = cache::request_anon<int>(2);

    EXPECT_NE(&val1, &val2);
}

TEST(CacheRegion, RequestAnonSpan)
{
    constexpr size_t count = 32;
    auto [sp, handle] = cache::request_anon<span_b>(count);
    EXPECT_EQ(sp.size(), count);
}

// ---------------------------------------------------------------------
// Custom type: FloatPair
// ---------------------------------------------------------------------

TEST(CacheRegionCustom, FloatPairCreateAnon)
{
    auto [fp, handle] = cache::request_anon<sardine_test::FloatPair>(3.14f, 2.72f);

    EXPECT_FLOAT_EQ(fp.first(),  3.14f);
    EXPECT_FLOAT_EQ(fp.second(), 2.72f);
}

TEST(CacheRegionCustom, FloatPairTagIsIdempotent)
{
    auto tag = generate_uuid();

    auto [fp1, h1] = cache::request<sardine_test::FloatPair>(tag, 1.0f, 2.0f);
    fp1.data[0] = 9.9f;

    // Same tag → same backing float[2]; the written value must be visible.
    auto [fp2, h2] = cache::request<sardine_test::FloatPair>(tag, 5.0f, 6.0f);
    EXPECT_EQ(fp1.data, fp2.data);
    EXPECT_FLOAT_EQ(fp2.first(), 9.9f);
    EXPECT_FLOAT_EQ(fp2.second(), 2.0f);
}

// ---------------------------------------------------------------------
// cache_issuer
// ---------------------------------------------------------------------

TEST(CacheIssuer, SchemeIsCache)
{
    EXPECT_EQ(cache::cache_issuer{}.scheme(),                cache::manifest_scheme);
    EXPECT_EQ(cache::cache_issuer{generate_uuid()}.scheme(), cache::manifest_scheme);
}

TEST(CacheIssuer, ManifestHasSchemeAndData)
{
    const cache::cache_issuer iss;
    auto manifest = iss.make_manifest(make_mapping_descriptor<int>());

    EXPECT_TRUE(manifest.contains(scheme_key));
    EXPECT_TRUE(manifest.contains(data_key));
    EXPECT_EQ(manifest.at(scheme_key).as_string(), cache::manifest_scheme);
}

TEST(CacheIssuer, ScalarClaimRoundTrip)
{
    auto tag = generate_uuid();
    const cache::cache_issuer iss{tag};
    auto manifest = iss.make_manifest(make_mapping_descriptor<int>());

    auto ctx   = sardine::context{};
    auto claim = ctx.from_manifest<memory::request<int&>>(manifest);
    ASSERT_TRUE(claim) << "claim failed: " << fmt::to_string(emu::pretty(claim.error()));

    int& value = claim.value().value;
    value = 123;
    EXPECT_EQ(value, 123);

    // Re-claiming the same manifest must alias the same cache slot.
    auto claim2 = ctx.from_manifest<memory::request<int&>>(manifest);
    ASSERT_TRUE(claim2) << "claim2 failed: " << fmt::to_string(emu::pretty(claim2.error()));

    EXPECT_EQ(&value, &claim2.value().value.get());
}

// ---------------------------------------------------------------------
// cache::pointer
// ---------------------------------------------------------------------

TEST(CachePointer, OpenOrCreateScalar)
{
    auto tag = generate_uuid();
    cache::pointer ptr{tag};

    auto [val, handle] = ptr.open_or_create<int>(77);
    EXPECT_EQ(val, 77);

    // A second open_or_create with the same tag must reuse the existing slot.
    auto [val2, handle2] = ptr.open_or_create<int>(99);
    EXPECT_EQ(val2, 77);
    EXPECT_EQ(&val, &val2);
}

TEST(CachePointer, OpenOrCreateCustomType)
{
    auto tag = generate_uuid();
    cache::pointer ptr{tag};

    auto [fp, h1] = ptr.open_or_create<sardine_test::FloatPair>(1.5f, 2.5f);
    EXPECT_FLOAT_EQ(fp.first(),  1.5f);
    EXPECT_FLOAT_EQ(fp.second(), 2.5f);

    // Second call on the same pointer must return the same data.
    auto [fp2, h2] = ptr.open_or_create<sardine_test::FloatPair>(0.f, 0.f);
    EXPECT_EQ(fp.data, fp2.data);
}

} // namespace
