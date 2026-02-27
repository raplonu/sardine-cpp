#include <gtest/gtest.h>

#include <sardine/cache.hpp>

using namespace sardine;

namespace
{

    TEST(Cache, ScalarTest)
    {
        int& scalar = cache::request<int>(42);

        ASSERT_EQ(scalar, 42);
    }

    TEST(Cache, StringTest)
    {
        auto str = cache::request<std::string_view>("Hello, World!");

        ASSERT_EQ(str, "Hello, World!");

    }

} // namespace
