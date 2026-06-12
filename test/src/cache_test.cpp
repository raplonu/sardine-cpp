#include <gtest/gtest.h>

#include <sardine/region/cache.hpp>

using namespace sardine;

namespace
{

    // TEST(Cache, ScalarTest)
    // {
    //     int& scalar = cache::request<int>(42);

    //     ASSERT_EQ(scalar, 42);
    // }

    // TEST(Cache, StringTest)
    // {
    //     auto str = cache::request<std::string_view>("Hello, World!");

    //     ASSERT_EQ(str, "Hello, World!");

    // }

    // TEST(Cache, VectorTest)
    // {
    //     try {
    //         auto vec = cache::request<sardine::region::managed::vector<int>>(512, 0);

    //         ASSERT_EQ(vec.size(), 512);

    //     } catch (const std::exception& e) {
    //         fmt::print(stderr, "Cache allocation failed: {}\n", e.what());
    //     }
    // }

} // namespace
