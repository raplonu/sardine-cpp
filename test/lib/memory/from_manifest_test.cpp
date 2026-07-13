#include <gtest/gtest.h>
#include <config.hpp>
#include <memory/manifest_aware_types.hpp>

#include <sardine/sardine.hpp>
#include <sardine/memory.hpp>
#include <sardine/region/host.hpp>
#include <sardine/region/cache.hpp>
#include <sardine/region/managed.hpp>

#include <emu/mdspan.hpp>
#include <emu/detail/mdspan_types.hpp>

#include <span>
#include <string>
#include <vector>

using namespace sardine;
namespace host = sardine::region::host;

namespace
{

// =====================================================================
// Concepts: cpts::manifest_aware / not_manifest_aware
// =====================================================================

static_assert(not cpts::manifest_aware<int>);
static_assert(    cpts::not_manifest_aware<int>);
static_assert(not cpts::manifest_aware<std::span<int>>);

static_assert(cpts::manifest_aware<sardine_test::RequestField>);
static_assert(cpts::manifest_aware<sardine_test::ManagedFnField>);
static_assert(cpts::manifest_aware<sardine_test::EmplaceField>);
static_assert(cpts::manifest_aware<sardine_test::PlainValues>);
static_assert(cpts::manifest_aware<sardine_test::MultiBranch>);
static_assert(not cpts::not_manifest_aware<sardine_test::RequestField>);

// =====================================================================
// minimal_context_of<T>: recursively the most-derived of a type's
// from_manifest arguments' minimal contexts; host-only types stay at the
// sardine::context floor.
// =====================================================================

static_assert(std::same_as<minimal_context_of<memory::request<int&>>,       sardine::context>);
static_assert(std::same_as<minimal_context_of<bool>,                        sardine::context>);
static_assert(std::same_as<minimal_context_of<sardine_test::RequestField>,  sardine::context>);
static_assert(std::same_as<minimal_context_of<sardine_test::EmplaceField>,  sardine::context>);
static_assert(std::same_as<minimal_context_of<sardine_test::NestedField>,   sardine::context>);
static_assert(std::same_as<minimal_context_of<sardine_test::MultiBranch>,   sardine::context>);

// =====================================================================
// Primary default_claim_mapper<T>: plain (not manifest-aware) types
// =====================================================================

TEST(FromManifestPrimary, ScalarRoundTrip)
{
    constexpr auto shm_name = "FromManifestPrimary.ScalarRoundTrip";
    auto _ = sardine_test::shm_remover(shm_name);

    auto manifest = sardine::make_manifest<memory::request<int&>>(host::shm_issuer{shm_name});

    auto ctx = sardine::context{};
    auto r   = ctx.from_manifest<memory::request<int&>>(manifest);
    ASSERT_TRUE(r) << "from_manifest failed: " << emu::pretty(r.error());

    int& value = r.value().value;

    // The returned reference must alias the underlying shm.
    auto shm = host::open_shm<int>(shm_name);
    EXPECT_EQ(&value, shm.data());

    value = 77;
    EXPECT_EQ(shm[0], 77);
}

TEST(FromManifestPrimary, ScalarCachedRoundTrip)
{

    auto manifest = sardine::make_manifest<memory::request<int&>>(cache::cache_issuer{});

    auto ctx = sardine::context{};
    auto r1  = ctx.from_manifest<memory::request<int&>>(manifest);
    auto r2  = ctx.from_manifest<memory::request<int&>>(manifest);
    ASSERT_TRUE(r1) << "from_manifest failed: " << emu::pretty(r1.error());
    ASSERT_TRUE(r2) << "from_manifest failed: " << emu::pretty(r2.error());

    int& v1 = r1.value().value;
    const int& v2 = r2.value().value;
    EXPECT_EQ(&v1, &v2);

    v1 = 5;
    EXPECT_EQ(v2, 5);
}

// access_type_of<T> is only defined for scalar/pointer mappers, so the primary
// path supports a pointer request: type_mapper<int*> returns the address itself.
TEST(FromManifestPrimary, PointerYieldsAddress)
{
    constexpr auto shm_name = "FromManifestPrimary.PointerYieldsAddress";
    auto _ = sardine_test::shm_remover(shm_name);

    auto manifest = sardine::make_manifest<memory::request<int&>>(host::shm_issuer{shm_name});

    auto ctx = sardine::context{};
    auto r   = ctx.from_manifest<memory::request<int*>>(manifest);
    ASSERT_TRUE(r) << "from_manifest failed: " << emu::pretty(r.error());

    int* ptr = r.value().value;
    auto shm  = host::open_shm<int>(shm_name);
    EXPECT_EQ(ptr, shm.data());

    *ptr = 21;
    EXPECT_EQ(shm[0], 21);
}

TEST(FromManifestPrimary, ConstScalarReadsMutableBacking)
{
    constexpr auto shm_name = "FromManifestPrimary.ConstScalarReadsMutableBacking";
    auto _ = sardine_test::shm_remover(shm_name);

    // host::shm_issuer{shm_name}.make_manifest(make_mapping_descriptor<int>());
    auto manifest = sardine::make_manifest<memory::request<int&>>(host::shm_issuer{shm_name});

    host::open_or_create_shm<int>(shm_name, 1)[0] = 314;

    auto ctx = sardine::context{};
    auto r   = ctx.from_manifest<memory::request<const int&>>(manifest);
    ASSERT_TRUE(r) << "from_manifest failed: " << emu::pretty(r.error());

    const int& value = r.value().value;
    EXPECT_EQ(value, 314);
}

TEST(FromManifestPrimary, ContextKeepsMemoryAliveAcrossClaims)
{
    constexpr auto shm_name = "FromManifestPrimary.ContextKeepsMemoryAliveAcrossClaims";
    auto _ = sardine_test::shm_remover(shm_name);

    auto manifest = sardine::make_manifest<memory::request<int&>>(host::shm_issuer{shm_name});

    auto ctx = sardine::context{};

    // The context owns each claimed package, so re-claiming the same manifest
    // resolves to the same shm-backed object.
    auto r1 = ctx.from_manifest<memory::request<int&>>(manifest);
    auto r2 = ctx.from_manifest<memory::request<int&>>(manifest);

    ASSERT_TRUE(r1) << emu::pretty(r1.error());
    ASSERT_TRUE(r2) << emu::pretty(r2.error());

    int& v1 = r1.value().value;
    const int& v2 = r2.value().value;
    EXPECT_EQ(&v1, &v2);

    v1 = 5;
    EXPECT_EQ(v2, 5);
}

// ---- error paths (return error, never throw) ------------------------

TEST(FromManifestPrimary, UnknownSchemeIsError)
{
    auto ctx = sardine::context{};

    // Scheme lookup fails before the mapping is ever parsed.
    const json::object manifest{
        {scheme_key, "no_such_scheme"},
        {data_key,   json::object{}},
    };

    auto r = ctx.from_manifest<memory::request<int&>>(manifest);
    EXPECT_FALSE(r) << "expected an error for an unknown scheme";
}

TEST(FromManifestPrimary, NonObjectManifestIsError)
{
    auto ctx = sardine::context{};

    // A bare number is not a manifest object.
    auto r = ctx.from_manifest<memory::request<int&>>(json::value(42));
    EXPECT_FALSE(r);
}

TEST(FromManifestPrimary, ConstMismatchIsError)
{
    constexpr auto shm_name = "FromManifestPrimary.ConstMismatchIsError";
    auto _ = sardine_test::shm_remover(shm_name);

    // Mapping declares the data const; claiming it as mutable int must fail the
    // mapper const check rather than silently aliasing.
    auto manifest = sardine::make_manifest<memory::request<const int&>>(host::shm_issuer{shm_name});

    // host::shm_issuer{shm_name}.make_manifest(
    //     make_mapping_descriptor<int>(/*extents=*/{}, /*strides=*/{}, /*offset=*/0, /*is_const=*/true));

    auto ctx = sardine::context{};
    auto r   = ctx.from_manifest<memory::request<int&>>(manifest);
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

    auto ctx = sardine::context{};

    auto r1 = ctx.from_manifest<sardine_test::RequestField>(manifest);
    auto r2 = ctx.from_manifest<sardine_test::RequestField>(manifest);
    ASSERT_TRUE(r1) << emu::pretty(r1.error());
    ASSERT_TRUE(r2) << emu::pretty(r2.error());

    auto a = r1.value();
    auto b = r2.value();

    EXPECT_TRUE(a.flag);

    auto shm = host::open_shm<int>(shm_name);
    EXPECT_EQ(shm.data(), &a.value);

    a.value = 42;
    EXPECT_EQ(b.value, 42);   // both views alias the same shm
}

// claim_managed_fn: factory builds the value, framework emplaces it (cache scheme).
TEST(FromManifestAware, ManagedFnViaCache)
{
    auto manifest = sardine::make_manifest<sardine_test::ManagedFnField>(
        cache::cache_issuer{}, 7, 'x', /*b=*/true);

    auto ctx = sardine::context{};

    auto r1 = ctx.from_manifest<sardine_test::ManagedFnField>(manifest);
    auto r2 = ctx.from_manifest<sardine_test::ManagedFnField>(manifest);
    ASSERT_TRUE(r1) << emu::pretty(r1.error());
    ASSERT_TRUE(r2) << emu::pretty(r2.error());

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

    auto manifest = sardine::make_manifest<sardine_test::EmplaceField>(
        region::managed::issuer{shm_name, "the_int"}, /*init=*/55);

    auto ctx = sardine::context{};

    auto r1 = ctx.from_manifest<sardine_test::EmplaceField>(manifest);
    auto r2 = ctx.from_manifest<sardine_test::EmplaceField>(manifest);
    ASSERT_TRUE(r1) << emu::pretty(r1.error());
    ASSERT_TRUE(r2) << emu::pretty(r2.error());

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
    auto manifest = sardine::make_manifest<sardine_test::PlainValues>(13, "hello", /*on=*/true);

    auto ctx = sardine::context{};
    auto r   = ctx.from_manifest<sardine_test::PlainValues>(manifest);
    ASSERT_TRUE(r) << emu::pretty(r.error());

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
    auto guard_a = sardine_test::shm_remover(shm_a);
    auto guard_b = sardine_test::shm_remover(shm_b);

    auto manifest = sardine::make_manifest<sardine_test::MultiBranch>(
        host::shm_issuer{shm_a}, host::shm_issuer{shm_b}, /*flag=*/false);

    auto ctx = sardine::context{};
    auto r   = ctx.from_manifest<sardine_test::MultiBranch>(manifest);
    ASSERT_TRUE(r) << emu::pretty(r.error());

    auto v = r.value();
    EXPECT_FALSE(v.flag);
    EXPECT_EQ(&v.a, host::open_shm<int>(shm_a).data());
    EXPECT_EQ(&v.b, host::open_shm<int>(shm_b).data());
    EXPECT_NE(&v.a, &v.b);

    v.a = 1; v.b = 2;
    EXPECT_EQ(host::open_shm<int>(shm_a)[0], 1);
    EXPECT_EQ(host::open_shm<int>(shm_b)[0], 2);
}

// Recursive resolution: a manifest-aware outer whose from_manifest takes a
// manifest-aware inner (which itself takes a memory-backed value + a bool).
TEST(FromManifestAware, RecursiveManifestAwareResolution)
{
    constexpr auto shm_name = "FromManifestAware.RecursiveManifestAwareResolution";
    auto _ = sardine_test::shm_remover(shm_name);

    auto manifest = sardine_test::NestedField::make_manifest(
        host::shm_issuer{shm_name}, /*flag=*/true, /*scale=*/10);

    auto ctx = sardine::context{};
    auto r   = ctx.from_manifest<sardine_test::NestedField>(manifest);
    ASSERT_TRUE(r) << emu::pretty(r.error());

    auto field = r.value();
    EXPECT_EQ(field.scale, 10);
    EXPECT_TRUE(field.inner.flag);

    auto shm = host::open_shm<int>(shm_name);
    EXPECT_EQ(&field.inner.value, shm.data());

    field.inner.value = 7;
    EXPECT_EQ(shm[0], 7);
}

// A non-array manifest cannot satisfy a manifest-aware type.
TEST(FromManifestAware, NonArrayManifestIsError)
{
    auto ctx = sardine::context{};
    auto r   = ctx.from_manifest<sardine_test::PlainValues>(json::object{});
    EXPECT_FALSE(r);
}

// An inner element that fails to resolve propagates as an error result.
TEST(FromManifestAware, InnerElementErrorPropagates)
{
    auto ctx = sardine::context{};

    // RequestField wants [ <memory object>, <bool> ]; give it a bad first element.
    const json::array manifest{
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

    auto manifest = sardine::make_manifest<memory::request<int&>>(host::shm_issuer{shm_name});

    auto ctx = sardine::context{};
    int& value = ctx.from_manifest_or_throw<memory::request<int&>>(manifest).value;

    value = 88;
    EXPECT_EQ(host::open_shm<int>(shm_name)[0], 88);
}

// Value result: a manifest-aware type returned by value comes back as a value.
TEST(FromManifestOrThrow, ManifestAwareReturnsValue)
{
    auto manifest = sardine::make_manifest<sardine_test::PlainValues>(9, "v", /*on=*/false);

    auto ctx   = sardine::context{};
    auto value = ctx.from_manifest_or_throw<sardine_test::PlainValues>(manifest);

    EXPECT_EQ(value.n, 9);
    EXPECT_EQ(value.label, "v");
    EXPECT_FALSE(value.on);
}

TEST(FromManifestOrThrow, ThrowsOnError)
{
    auto ctx = sardine::context{};

    const json::object manifest{
        {scheme_key, "no_such_scheme"},
        {data_key,   json::object{}},
    };

    EXPECT_ANY_THROW(ctx.from_manifest_or_throw<memory::request<int&>>(manifest));
}

// =====================================================================
// View types: std::span and mdspan through the primary path
// =====================================================================

// access_type_of<span> == span (idempotent), unlike scalars where it is int&.
static_assert(std::same_as<access_type_of<std::span<int>>, std::span<int>>);

TEST(FromManifestSpan, AliasesBackingMemory)
{
    constexpr auto shm_name = "FromManifestSpan.AliasesBackingMemory";
    auto _ = sardine_test::shm_remover(shm_name);

    auto manifest = sardine::make_manifest<memory::request<std::span<int>>>(
        host::shm_issuer{shm_name}, /* size = */ 4
    );

    auto ctx = sardine::context{};
    auto r   = ctx.from_manifest<memory::request<std::span<int>>>(manifest);
    ASSERT_TRUE(r) << "from_manifest failed: " << emu::pretty(r.error());

    const std::span<int> sp = r.value().value;
    ASSERT_EQ(sp.size(), 4u);

    auto shm = host::open_shm<int>(shm_name);
    EXPECT_EQ(sp.data(), shm.data());   // a span is a view: it aliases the shm

    sp[0] = 10; sp[3] = 40;
    EXPECT_EQ(shm[0], 10);
    EXPECT_EQ(shm[3], 40);
}

TEST(FromManifestSpan, ConstElementReadsMutableBacking)
{
    constexpr auto shm_name = "FromManifestSpan.ConstElementReadsMutableBacking";
    auto _ = sardine_test::shm_remover(shm_name);

    auto manifest = sardine::make_manifest<memory::request<std::span<const int>>>(host::shm_issuer{shm_name}, /* size = */ 3);

    auto seed = host::open_or_create_shm<int>(shm_name, 3);
    seed[0] = 7; seed[1] = 8; seed[2] = 9;

    auto ctx = sardine::context{};
    auto r   = ctx.from_manifest<memory::request<std::span<const int>>>(manifest);
    ASSERT_TRUE(r) << "from_manifest failed: " << emu::pretty(r.error());

    const std::span<const int> sp = r.value().value;
    ASSERT_EQ(sp.size(), 3u);
    EXPECT_EQ(sp.data(), seed.data());
    EXPECT_EQ(sp[1], 8);
}

// Idempotence: claim<std::span<int>> resolves directly (no claim<int&> dance).
TEST(FromManifestSpan, ClaimSpanDirectly)
{
    constexpr auto shm_name = "FromManifestSpan.ClaimSpanDirectly";
    auto _ = sardine_test::shm_remover(shm_name);

    auto manifest = sardine::make_manifest<memory::request<std::span<int>>>(host::shm_issuer{shm_name}, /* size = */ 2);

    auto ctx = sardine::context{};
    auto c   = ctx.from_manifest<memory::request<std::span<int>>>(manifest);
    ASSERT_TRUE(c) << "claim failed: " << emu::pretty(c.error());

    const std::span<int> sp = c.value().value;
    ASSERT_EQ(sp.size(), 2u);
    EXPECT_EQ(sp.data(), host::open_shm<int>(shm_name).data());
}

TEST(FromManifestMdspan, ContiguousRowMajorRoundTrip)
{
    constexpr auto shm_name = "FromManifestMdspan.ContiguousRowMajorRoundTrip";
    auto _ = sardine_test::shm_remover(shm_name);

    using md2_t = emu::mdspan<int, emu::dims<2>>;   // layout_right by default

    // A 2x4 row-major tensor.
    auto manifest = sardine::make_manifest<memory::request<md2_t>>(host::shm_issuer{shm_name}, md2_t::mapping_type(std::array{2, 4}));

    auto ctx = sardine::context{};
    auto r   = ctx.from_manifest<memory::request<md2_t>>(manifest);
    ASSERT_TRUE(r) << "from_manifest failed: " << emu::pretty(r.error());

    const md2_t md = r.value().value;
    ASSERT_EQ(md.rank(), 2u);
    EXPECT_EQ(md.extent(0), 2u);
    EXPECT_EQ(md.extent(1), 4u);

    auto shm = host::open_shm<int>(shm_name);
    EXPECT_EQ(md.data_handle(), shm.data());   // mdspan aliases the shm

    md[1, 2] = 99;                              // row-major: index 1*4 + 2 == 6
    EXPECT_EQ(shm[6], 99);
}

TEST(FromManifestMdspan, StridedRoundTripPreservesStrides)
{
    constexpr auto shm_name = "FromManifestMdspan.StridedRoundTripPreservesStrides";
    auto _ = sardine_test::shm_remover(shm_name);

    using md1s_t = emu::mdspan<int, emu::dims<1>, emu::layout_stride>;

    // A 1D view of 3 elements with stride 2 over a 5-element backing.
    auto manifest = sardine::make_manifest<memory::request<md1s_t>>(host::shm_issuer{shm_name}, md1s_t::mapping_type(std::array{3}, std::array{2}));

    auto seed = host::open_or_create_shm<int>(shm_name, 5);
    for (int i = 0; i < 5; ++i) seed[i] = i;     // 0 1 2 3 4

    auto ctx = sardine::context{};
    auto r   = ctx.from_manifest<memory::request<md1s_t>>(manifest);
    ASSERT_TRUE(r) << "from_manifest failed: " << emu::pretty(r.error());

    const md1s_t md = r.value().value;
    ASSERT_EQ(md.rank(), 1u);
    EXPECT_EQ(md.extent(0), 3u);
    EXPECT_EQ(md.stride(0), 2u);
    EXPECT_EQ(md.data_handle(), seed.data());

    EXPECT_EQ(md[0], 0);   // seed[0]
    EXPECT_EQ(md[1], 2);   // seed[2]
    EXPECT_EQ(md[2], 4);   // seed[4]

    md[1] = 42;
    EXPECT_EQ(seed[2], 42);
}

// Nested: a manifest-aware type whose from_manifest takes request<std::span<float>>.
TEST(FromManifestSpan, NestedRequestSpanInManifestAwareType)
{
    constexpr auto shm_name = "FromManifestSpan.NestedRequestSpanInManifestAwareType";
    auto _ = sardine_test::shm_remover(shm_name);

    auto manifest = sardine_test::SpanRequestField::make_manifest(
        host::shm_issuer{shm_name}, /*n=*/5);

    auto ctx = sardine::context{};
    auto r   = ctx.from_manifest<sardine_test::SpanRequestField>(manifest);
    ASSERT_TRUE(r) << emu::pretty(r.error());

    auto field = r.value();
    ASSERT_EQ(field.values.size(), 5u);
    EXPECT_EQ(field.values.data(), host::open_shm<float>(shm_name).data());

    field.values[2] = 1.5f;
    EXPECT_FLOAT_EQ(host::open_shm<float>(shm_name)[2], 1.5f);
}

// ---- view-type error paths (check() failures return errors) ----------

TEST(FromManifestView, RankMismatchIsError)
{
    constexpr auto shm_name = "FromManifestView.RankMismatchIsError";
    auto _ = sardine_test::shm_remover(shm_name);

    // 1D descriptor, claimed as a 2D mdspan -> rank check fails.
    auto manifest = host::shm_issuer{shm_name}.make_manifest(
        make_mapping_descriptor<int>(std::vector<size_t>{4}));

    auto ctx = sardine::context{};
    auto r   = ctx.from_manifest<memory::request<emu::mdspan<int, emu::dims<2>>>>(manifest);
    EXPECT_FALSE(r) << "expected a rank-mismatch error";
}

TEST(FromManifestView, ItemSizeMismatchIsError)
{
    constexpr auto shm_name = "FromManifestView.ItemSizeMismatchIsError";
    auto _ = sardine_test::shm_remover(shm_name);

    // int-typed mapping claimed as span<double> -> item size check fails.
    auto manifest = host::shm_issuer{shm_name}.make_manifest(
        make_mapping_descriptor<int>(std::vector<size_t>{4}));

    auto ctx = sardine::context{};
    auto r   = ctx.from_manifest<memory::request<std::span<double>>>(manifest);
    EXPECT_FALSE(r) << "expected an item-size-mismatch error";
}

TEST(FromManifestView, ConstMismatchIsError)
{
    constexpr auto shm_name = "FromManifestView.ConstMismatchIsError";
    auto _ = sardine_test::shm_remover(shm_name);

    // Mapping declares const; claiming a mutable span must fail the const check.
    auto manifest = host::shm_issuer{shm_name}.make_manifest(
        make_mapping_descriptor<int>(std::vector<size_t>{4}, /*strides=*/{}, /*offset=*/0, /*is_const=*/true));

    auto ctx = sardine::context{};
    auto r   = ctx.from_manifest<memory::request<std::span<int>>>(manifest);
    EXPECT_FALSE(r) << "expected a const-mismatch error";
}

} // namespace
