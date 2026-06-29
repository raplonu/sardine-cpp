#include <sardine/manifest.hpp>
#include <sardine/memory.hpp>
#include <sardine/region/host.hpp>
#include <sardine/region/cache.hpp>

#include <gtest/gtest.h>
#include <config.hpp>

using namespace sardine;

struct MeSharedState
{
    int& value;

    bool flag;

    static json::array make_manifest(const memory::issuer& issuer, bool flag) {
        return {issuer.make_manifest(make_mapping_descriptor<int>()), flag};
    }

    static MeSharedState from_manifest(memory::request<int> req, bool flag) {
        return MeSharedState{req.value, flag};
    }
};

// Strategy 2: a value emplaced in a managed segment through a user factory.
struct Toto
{
    int i; char c; bool b;
};

struct MeManagedFn
{
    Toto& toto;

    static constexpr auto make_toto = [](int i, char c, bool b) {
        return Toto{ i, c, b };
    };

    static json::array make_manifest(const region::managed::pointer_issuer& issuer, int i, char c, bool b) {
        return json::array{ issuer.make_pointer(i, c, b) };
    }

    static MeManagedFn from_manifest(memory::managed_request_fn<decltype(make_toto)> req) {
        return MeManagedFn{ req.value };
    }
};

namespace
{

    TEST(CustomType, HostIntegerProCon)
    {
        constexpr auto shm_name = "CustomType.HostIntegerProCon";
        auto _ = sardine_test::shm_remover(shm_name);

        auto manifest = MeSharedState::make_manifest(region::host::shm_issuer{shm_name}, /* flag =  */ true);

        static_assert(sardine::memory::cpts::manifest_aware<MeSharedState>);

        auto ctx = sardine::memory::context{};

        auto maybe_mss_1 = ctx.from_manifest<MeSharedState>(manifest);
        auto maybe_mss_2 = ctx.from_manifest<MeSharedState>(manifest);

        EXPECT_TRUE(maybe_mss_1.has_value())  << "fail to open from " << manifest << "because " << fmt::to_string(emu::pretty(maybe_mss_1.error()));
        EXPECT_TRUE(maybe_mss_2.has_value())  << "fail to open from " << manifest << "because " << fmt::to_string(emu::pretty(maybe_mss_2.error()));

        auto mss_1 = maybe_mss_1.value();
        auto mss_2 = maybe_mss_2.value();

        auto shm = region::host::open_shm<int>(shm_name);

        int& mss_1_value = mss_1.value;
        int& mss_2_value = mss_2.value;

        EXPECT_EQ(shm.data(), &mss_1_value);

        mss_1_value = 42;

        EXPECT_EQ(mss_2_value, 42);
    }

    TEST(CustomType, ManagedFnProCon)
    {
        cache::cache_issuer issuer;

        auto manifest = MeManagedFn::make_manifest(issuer, 7, 'x', /* b = */ true);

        static_assert(sardine::memory::cpts::manifest_aware<MeManagedFn>);

        auto ctx = sardine::memory::context{};

        auto r1 = ctx.from_manifest<MeManagedFn>(manifest);
        auto r2 = ctx.from_manifest<MeManagedFn>(manifest);

        ASSERT_TRUE(r1.has_value()) << "fail to open from " << manifest << " because " << fmt::to_string(emu::pretty(r1.error()));
        ASSERT_TRUE(r2.has_value()) << "fail to open from " << manifest << " because " << fmt::to_string(emu::pretty(r2.error()));

        auto v1 = r1.value();
        auto v2 = r2.value();

        // open_or_create reuses the same entity -> same in-shm object aliased.
        EXPECT_EQ(&v1.toto, &v2.toto);
        EXPECT_EQ(v1.toto.i, 7);
        EXPECT_EQ(v1.toto.c, 'x');
        EXPECT_TRUE(v1.toto.b);

        v1.toto.i = 99;
        EXPECT_EQ(v2.toto.i, 99);
    }

} // namespace
