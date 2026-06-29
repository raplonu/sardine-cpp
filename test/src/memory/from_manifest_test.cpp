#include <gtest/gtest.h>
#include <config.hpp>
#include <memory/manifest_aware_types.hpp>

#include <sardine/manifest.hpp>
#include <sardine/memory.hpp>
#include <sardine/region/host.hpp>
#include <sardine/region/cache.hpp>
#include <sardine/region/managed.hpp>

#include <string>
#include <vector>

using namespace sardine;
namespace host = sardine::region::host;

namespace
{

// =====================================================================
// Concepts: cpts::manifest_aware / not_manifest_aware
// =====================================================================

static_assert(not memory::cpts::manifest_aware<int>);
static_assert(    memory::cpts::not_manifest_aware<int>);
static_assert(not memory::cpts::manifest_aware<std::span<int>>);

static_assert(memory::cpts::manifest_aware<sardine_test::RequestField>);
static_assert(memory::cpts::manifest_aware<sardine_test::ClaimField>);
static_assert(memory::cpts::manifest_aware<sardine_test::ManagedFnField>);
static_assert(memory::cpts::manifest_aware<sardine_test::EmplaceField>);
static_assert(memory::cpts::manifest_aware<sardine_test::PlainValues>);
static_assert(memory::cpts::manifest_aware<sardine_test::MultiBranch>);
static_assert(not memory::cpts::not_manifest_aware<sardine_test::RequestField>);

// =====================================================================
// Primary default_claim_mapper<T>: plain (not manifest-aware) types
// =====================================================================

TEST(FromManifestPrimary, ScalarRoundTrip)
{
    constexpr auto shm_name = "FromManifestPrimary.ScalarRoundTrip";
    auto _ = sardine_test::shm_remover(shm_name);

    auto manifest = host::shm_issuer{shm_name}.make_manifest(make_mapping_descriptor<int>());

    auto ctx = memory::context{};
    auto r   = ctx.from_manifest<int>(manifest);
    ASSERT_TRUE(r) << "from_manifest failed: " << fmt::to_string(emu::pretty(r.error()));

    int& value = r.value();

    // The returned reference must alias the underlying shm.
    auto shm = host::open_shm<int>(shm_name);
    EXPECT_EQ(&value, shm.data());

    value = 77;
    EXPECT_EQ(shm[0], 77);
}

// access_type_of<T> is only defined for scalar/pointer mappers, so the primary
// path supports a pointer request: type_mapper<int*> returns the address itself.
TEST(FromManifestPrimary, PointerYieldsAddress)
{
    constexpr auto shm_name = "FromManifestPrimary.PointerYieldsAddress";
    auto _ = sardine_test::shm_remover(shm_name);

    auto manifest = host::shm_issuer{shm_name}.make_manifest(make_mapping_descriptor<int>());

    auto ctx = memory::context{};
    auto r   = ctx.from_manifest<int*>(manifest);
    ASSERT_TRUE(r) << "from_manifest failed: " << fmt::to_string(emu::pretty(r.error()));

    int* ptr = r.value();
    auto shm  = host::open_shm<int>(shm_name);
    EXPECT_EQ(ptr, shm.data());

    *ptr = 21;
    EXPECT_EQ(shm[0], 21);
}

TEST(FromManifestPrimary, ConstScalarReadsMutableBacking)
{
    constexpr auto shm_name = "FromManifestPrimary.ConstScalarReadsMutableBacking";
    auto _ = sardine_test::shm_remover(shm_name);

    auto manifest = host::shm_issuer{shm_name}.make_manifest(make_mapping_descriptor<int>());

    host::open_or_create_shm<int>(shm_name, 1)[0] = 314;

    auto ctx = memory::context{};
    auto r   = ctx.from_manifest<const int>(manifest);
    ASSERT_TRUE(r) << "from_manifest failed: " << fmt::to_string(emu::pretty(r.error()));

    const int& value = r.value();
    EXPECT_EQ(value, 314);
}

TEST(FromManifestPrimary, ContextKeepsMemoryAliveAcrossClaims)
{
    constexpr auto shm_name = "FromManifestPrimary.ContextKeepsMemoryAliveAcrossClaims";
    auto _ = sardine_test::shm_remover(shm_name);

    auto manifest = host::shm_issuer{shm_name}.make_manifest(make_mapping_descriptor<int>());

    auto ctx = memory::context{};

    // The context owns each claimed package, so re-claiming the same manifest
    // resolves to the same shm-backed object.
    auto r1 = ctx.from_manifest<int>(manifest);
    auto r2 = ctx.from_manifest<int>(manifest);

    ASSERT_TRUE(r1) << fmt::to_string(emu::pretty(r1.error()));
    ASSERT_TRUE(r2) << fmt::to_string(emu::pretty(r2.error()));

    int& v1 = r1.value();
    int& v2 = r2.value();
    EXPECT_EQ(&v1, &v2);

    v1 = 5;
    EXPECT_EQ(v2, 5);
}

// ---- error paths (return error, never throw) ------------------------

TEST(FromManifestPrimary, UnknownSchemeIsError)
{
    auto ctx = memory::context{};

    // Scheme lookup fails before the mapping is ever parsed.
    json::object manifest{
        {scheme_key, "no_such_scheme"},
        {data_key,   json::object{}},
    };

    auto r = ctx.from_manifest<int>(manifest);
    EXPECT_FALSE(r) << "expected an error for an unknown scheme";
}

TEST(FromManifestPrimary, NonObjectManifestIsError)
{
    auto ctx = memory::context{};

    // A bare number is not a manifest object.
    auto r = ctx.from_manifest<int>(json::value(42));
    EXPECT_FALSE(r);
}

TEST(FromManifestPrimary, ConstMismatchIsError)
{
    constexpr auto shm_name = "FromManifestPrimary.ConstMismatchIsError";
    auto _ = sardine_test::shm_remover(shm_name);

    // Mapping declares the data const; claiming it as mutable int must fail the
    // mapper const check rather than silently aliasing.
    auto manifest = host::shm_issuer{shm_name}.make_manifest(
        make_mapping_descriptor<int>(/*extents=*/{}, /*strides=*/{}, /*offset=*/0, /*is_const=*/true));

    auto ctx = memory::context{};
    auto r   = ctx.from_manifest<int>(manifest);
    EXPECT_FALSE(r) << "expected a const-mismatch error";
}

// =====================================================================
// manifest_aware default_claim_mapper<T>: every claim_converter branch
// =====================================================================

// claim_request + claim_value
TEST(FromManifestAware, RequestAndPlainValue)
{
    constexpr auto shm_name = "FromManifestAware.RequestAndPlainValue";
    auto _ = sardine_test::shm_remover(shm_name);

    auto manifest = sardine_test::RequestField::make_manifest(
        host::shm_issuer{shm_name}, /*flag=*/true);

    auto ctx = memory::context{};

    auto r1 = ctx.from_manifest<sardine_test::RequestField>(manifest);
    auto r2 = ctx.from_manifest<sardine_test::RequestField>(manifest);
    ASSERT_TRUE(r1) << fmt::to_string(emu::pretty(r1.error()));
    ASSERT_TRUE(r2) << fmt::to_string(emu::pretty(r2.error()));

    auto a = r1.value();
    auto b = r2.value();

    EXPECT_TRUE(a.flag);

    auto shm = host::open_shm<int>(shm_name);
    EXPECT_EQ(shm.data(), &a.value);

    a.value = 42;
    EXPECT_EQ(b.value, 42);   // both views alias the same shm
}

// claim_claim: the claim<int> branch hands the owning package to the caller.
TEST(FromManifestAware, ClaimOwnsItsPackage)
{
    constexpr auto shm_name = "FromManifestAware.ClaimOwnsItsPackage";
    auto _ = sardine_test::shm_remover(shm_name);

    auto manifest = sardine_test::ClaimField::make_manifest(host::shm_issuer{shm_name});

    auto ctx = memory::context{};
    auto r   = ctx.from_manifest<sardine_test::ClaimField>(manifest);
    ASSERT_TRUE(r) << fmt::to_string(emu::pretty(r.error()));

    auto field = std::move(r.value());
    field.ref() = 123;

    auto shm = host::open_shm<int>(shm_name);
    EXPECT_EQ(&field.ref(), shm.data());
    EXPECT_EQ(shm[0], 123);
}

// claim_managed_fn: factory builds the value, framework emplaces it (cache scheme).
TEST(FromManifestAware, ManagedFnViaCache)
{
    auto manifest = sardine_test::ManagedFnField::make_manifest(
        cache::cache_issuer{}, 7, 'x', /*b=*/true);

    auto ctx = memory::context{};

    auto r1 = ctx.from_manifest<sardine_test::ManagedFnField>(manifest);
    auto r2 = ctx.from_manifest<sardine_test::ManagedFnField>(manifest);
    ASSERT_TRUE(r1) << fmt::to_string(emu::pretty(r1.error()));
    ASSERT_TRUE(r2) << fmt::to_string(emu::pretty(r2.error()));

    auto v1 = r1.value();
    auto v2 = r2.value();

    // open_or_create reuses the same entity -> the same in-shm object is aliased.
    EXPECT_EQ(&v1.widget, &v2.widget);
    EXPECT_EQ(v1.widget.i, 7);
    EXPECT_EQ(v1.widget.c, 'x');
    EXPECT_TRUE(v1.widget.b);

    v1.widget.i = 99;
    EXPECT_EQ(v2.widget.i, 99);
}

// claim_managed_emplace: framework constructs T in-place from parsed args
// (managed scheme -> exercises the managed::pointer arm of memory::pointer).
TEST(FromManifestAware, EmplaceViaManaged)
{
    constexpr auto shm_name = "FromManifestAware.EmplaceViaManaged";
    auto _ = sardine_test::shm_remover(shm_name);

    auto manifest = sardine_test::EmplaceField::make_manifest(
        region::managed::issuer{shm_name, "the_int"}, /*init=*/55);

    auto ctx = memory::context{};

    auto r1 = ctx.from_manifest<sardine_test::EmplaceField>(manifest);
    auto r2 = ctx.from_manifest<sardine_test::EmplaceField>(manifest);
    ASSERT_TRUE(r1) << fmt::to_string(emu::pretty(r1.error()));
    ASSERT_TRUE(r2) << fmt::to_string(emu::pretty(r2.error()));

    auto v1 = r1.value();
    auto v2 = r2.value();

    EXPECT_EQ(&v1.value, &v2.value);
    EXPECT_EQ(v1.value, 55);

    v1.value = 77;
    EXPECT_EQ(v2.value, 77);
}

// claim_value: a manifest made entirely of plain JSON values, no memory backing.
TEST(FromManifestAware, PlainValuesOnly)
{
    auto manifest = sardine_test::PlainValues::make_manifest(13, "hello", /*on=*/true);

    auto ctx = memory::context{};
    auto r   = ctx.from_manifest<sardine_test::PlainValues>(manifest);
    ASSERT_TRUE(r) << fmt::to_string(emu::pretty(r.error()));

    auto v = r.value();
    EXPECT_EQ(v.n, 13);
    EXPECT_EQ(v.label, "hello");
    EXPECT_TRUE(v.on);
}

// Several memory-backed elements plus a plain value, resolved in order.
TEST(FromManifestAware, MultipleElementsInOneManifest)
{
    constexpr auto shm_a = "FromManifestAware.MultipleElementsInOneManifest.a";
    constexpr auto shm_b = "FromManifestAware.MultipleElementsInOneManifest.b";
    auto _a = sardine_test::shm_remover(shm_a);
    auto _b = sardine_test::shm_remover(shm_b);

    auto manifest = sardine_test::MultiBranch::make_manifest(
        host::shm_issuer{shm_a}, host::shm_issuer{shm_b}, /*flag=*/false);

    auto ctx = memory::context{};
    auto r   = ctx.from_manifest<sardine_test::MultiBranch>(manifest);
    ASSERT_TRUE(r) << fmt::to_string(emu::pretty(r.error()));

    auto v = r.value();
    EXPECT_FALSE(v.flag);
    EXPECT_EQ(&v.a, host::open_shm<int>(shm_a).data());
    EXPECT_EQ(&v.b, host::open_shm<int>(shm_b).data());
    EXPECT_NE(&v.a, &v.b);

    v.a = 1; v.b = 2;
    EXPECT_EQ(host::open_shm<int>(shm_a)[0], 1);
    EXPECT_EQ(host::open_shm<int>(shm_b)[0], 2);
}

// A non-array manifest cannot satisfy a manifest-aware type.
TEST(FromManifestAware, NonArrayManifestIsError)
{
    auto ctx = memory::context{};
    auto r   = ctx.from_manifest<sardine_test::PlainValues>(json::object{});
    EXPECT_FALSE(r);
}

// An inner element that fails to resolve propagates as an error result.
TEST(FromManifestAware, InnerElementErrorPropagates)
{
    auto ctx = memory::context{};

    // RequestField wants [ <memory object>, <bool> ]; give it a bad first element.
    json::array manifest{
        json::object{ {scheme_key, "no_such_scheme"}, {data_key, json::object{}} },
        true,
    };

    auto r = ctx.from_manifest<sardine_test::RequestField>(manifest);
    EXPECT_FALSE(r);
}

// =====================================================================
// context::from_manifest_or_throw
// =====================================================================

// Reference result: the reference_wrapper branch unwraps to a live int&.
TEST(FromManifestOrThrow, ScalarReturnsReference)
{
    constexpr auto shm_name = "FromManifestOrThrow.ScalarReturnsReference";
    auto _ = sardine_test::shm_remover(shm_name);

    auto manifest = host::shm_issuer{shm_name}.make_manifest(make_mapping_descriptor<int>());

    auto ctx = memory::context{};
    int& value = ctx.from_manifest_or_throw<int>(manifest);

    value = 88;
    EXPECT_EQ(host::open_shm<int>(shm_name)[0], 88);
}

// Value result: a manifest-aware type returned by value comes back as a value.
TEST(FromManifestOrThrow, ManifestAwareReturnsValue)
{
    auto manifest = sardine_test::PlainValues::make_manifest(9, "v", /*on=*/false);

    auto ctx   = memory::context{};
    auto value = ctx.from_manifest_or_throw<sardine_test::PlainValues>(manifest);

    EXPECT_EQ(value.n, 9);
    EXPECT_EQ(value.label, "v");
    EXPECT_FALSE(value.on);
}

TEST(FromManifestOrThrow, ThrowsOnError)
{
    auto ctx = memory::context{};

    json::object manifest{
        {scheme_key, "no_such_scheme"},
        {data_key,   json::object{}},
    };

    EXPECT_ANY_THROW(ctx.from_manifest_or_throw<int>(manifest));
}

} // namespace
