#include <sardine/manifest.hpp>
#include <sardine/region/host.hpp>

#include <emu/owned_ref.hpp>

#include <gtest/gtest.h>
#include <config.hpp>

using namespace sardine;

struct MeSharedState
{
    emu::owned_ref<int> value;

    bool flag;

    static json::array make_manifest(const memory::factory& factory, bool flag) {
        return {factory.make_manifest(make_mapping_descriptor<int>()), flag};
    }

    static MeSharedState from_manifest(memory::request<int> request, bool flag) {
        auto [ref, pkg] = std::move(request);

        return MeSharedState{emu::owned_ref<int>(ref, emu::capsule(std::move(pkg))), flag};
    }
};

namespace
{

    TEST(CustomType, HostIntegerProCon)
    {        
        constexpr auto shm_name = "CustomType.HostIntegerProCon";
        auto _ = sardine_test::shm_remover(shm_name);

        auto manifest = MeSharedState::make_manifest(region::host::shm_factory{shm_name}, /* flag =  */ true);

        auto maybe_mss_1 = sardine::from_manifest<MeSharedState>(manifest);
        auto maybe_mss_2 = sardine::from_manifest<MeSharedState>(manifest);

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

} // namespace
