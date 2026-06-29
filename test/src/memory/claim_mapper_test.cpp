#include <gtest/gtest.h>
#include <config.hpp>

#include <sardine/manifest.hpp>
#include <sardine/memory.hpp>
#include <sardine/region/host.hpp>

using namespace sardine;
namespace host = sardine::region::host;

namespace
{
    // These tests exercise the *primary* default_claim_mapper<T> template
    // (memory.hpp): the one selected when T is NOT manifest-aware, i.e. a plain type
    // whose manifest is a single memory object rather than an array of per-parameter
    // manifests. The static_assert pins which template specialization is in play.
    static_assert(not memory::cpts::manifest_aware<int>);

    TEST(ClaimMapper, PrimaryScalarRoundTrip)
    {
        constexpr auto shm_name = "ClaimMapper.PrimaryScalarRoundTrip";
        auto _ = sardine_test::shm_remover(shm_name);

        // A plain int's manifest is a single memory object.
        auto manifest = host::shm_issuer{shm_name}.make_manifest(make_mapping_descriptor<int>());

        auto ctx = memory::context{};

        // Routes through default_claim_mapper<int>::from_manifest, which claims the
        // package, parks it in the context to keep the memory alive, and returns a view.
        auto r = ctx.from_manifest<int>(manifest);
        ASSERT_TRUE(r) << "from_manifest failed: " << fmt::to_string(emu::pretty(r.error()));

        int& value = r.value();

        // The returned reference must alias the underlying shm.
        auto shm = host::open_shm<int>(shm_name);
        EXPECT_EQ(&value, shm.data());

        value = 77;
        EXPECT_EQ(shm[0], 77);
    }

    TEST(ClaimMapper, PrimaryContextKeepsMemoryAlive)
    {
        constexpr auto shm_name = "ClaimMapper.PrimaryContextKeepsMemoryAlive";
        auto _ = sardine_test::shm_remover(shm_name);

        auto manifest = host::shm_issuer{shm_name}.make_manifest(make_mapping_descriptor<int>());

        auto ctx = memory::context{};

        // The context owns each claimed package, so re-claiming the same manifest
        // resolves to the same shm-backed object.
        auto r1 = ctx.from_manifest<int>(manifest);
        auto r2 = ctx.from_manifest<int>(manifest);

        ASSERT_TRUE(r1) << fmt::to_string(emu::pretty(r1.error()));
        ASSERT_TRUE(r2) << fmt::to_string(emu::pretty(r2.error()));

        // access_type_of<int> is reference_wrapper<int>; bind to int& to compare/write.
        int& v1 = r1.value();
        int& v2 = r2.value();

        EXPECT_EQ(&v1, &v2);

        v1 = 5;
        EXPECT_EQ(v2, 5);
    }

} // namespace
