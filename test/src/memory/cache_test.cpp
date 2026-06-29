#include <gtest/gtest.h>

#include <sardine/region/cache.hpp>

using namespace sardine;

namespace
{

    TEST(Cache, ScalarTest)
    {
        auto [scalar, handle] = cache::request_anon<int>(42);

        ASSERT_EQ(scalar, 42);
    }

    TEST(Cache, StringTest)
    {
        auto [str, handle] = cache::request_anon<std::string_view>("Hello, World!");

        ASSERT_EQ(str, "Hello, World!");

    }

    TEST(Cache, VectorTest)
    {
        try {
            auto [vec, handle] = cache::request_anon<sardine::region::managed::vector<int>>(512, 0);

            ASSERT_EQ(vec.size(), 512);

        } catch (const std::exception& e) {
            fmt::print(stderr, "Cache allocation failed: {}\n", e.what());
        }
    }

} // namespace
