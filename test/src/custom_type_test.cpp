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

    // template<typename ManifestFactory>
    // static manifest_request make_manifest_request(bool flag, ManifestFactory&& factory) {
    //     return {json::bj::value_from(flag), factory(make_shared_mapping_descriptor<int>())};
    // }

    // static result<MeSharedState> from_manifest(const json::value& manifest, emu::owned_ref<int> value) {
    //     auto flag = SARDINE_JSON_UNWRAP_TRY_VALUE_TO(manifest, bool);
    //     return MeSharedState{std::move(value), flag};
    // }


    template<typename ManifestFactory>
    static json::array make_manifest_request(bool flag, ManifestFactory&& factory) {
        return {json::bj::value_from(flag), factory(make_shared_mapping_descriptor<int>())};
    }

    static result<MeSharedState> from_manifest(const json::value& manifest, emu::owned_ref<int> value) {
        auto flag = SARDINE_JSON_UNWRAP_TRY_VALUE_TO(manifest, bool);
        return MeSharedState{std::move(value), flag};
    }
};

namespace
{

    TEST(CustomType, HostIntegerProCon)
    {

        
        constexpr auto shm_name = "HostIntegerProCon";
        
        auto manifest = MeSharedState::make_manifest_request(/* flag =  */ true, region::host::shm_factory{shm_name});
                    //   | region::host::manifest::make_shm_manifest(shm_name);

        auto maybe_mss_1 = from_manifest<MeSharedState>(manifest);
        auto maybe_mss_2 = from_manifest<MeSharedState>(manifest);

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
