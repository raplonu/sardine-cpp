#include <gtest/gtest.h>

#include <sardine/type/json.hpp>

#include <string>

using namespace sardine;
namespace json = sardine::json;

namespace
{

// =====================================================================
// Concepts
// =====================================================================

static_assert(cpts::has_json_to<int>);
static_assert(cpts::has_json_to<bool>);
static_assert(cpts::has_json_to<std::string>);
static_assert(cpts::has_json_from<int>);
static_assert(cpts::has_json_from<bool>);
static_assert(cpts::has_json_from<std::string>);

// =====================================================================
// try_value_to
// =====================================================================

TEST(TryValueTo, IntSuccess)
{
    auto r = json::try_value_to<int>(json::value{42});
    ASSERT_TRUE(r);
    EXPECT_EQ(r.value(), 42);
}

TEST(TryValueTo, BoolSuccess)
{
    auto r = json::try_value_to<bool>(json::value{true});
    ASSERT_TRUE(r);
    EXPECT_TRUE(r.value());
}

TEST(TryValueTo, StringSuccess)
{
    auto r = json::try_value_to<std::string>(json::value{"hello"});
    ASSERT_TRUE(r);
    EXPECT_EQ(r.value(), "hello");
}

TEST(TryValueTo, WrongTypeReturnsError)
{
    EXPECT_FALSE(json::try_value_to<int>(json::value{"not_a_number"}));
}

// =====================================================================
// try_access_value_to — object + key
// =====================================================================

TEST(TryAccessValueTo, ObjectKeyFound)
{
    const json::object obj{{"x", 7}, {"flag", true}};

    auto ri = json::try_access_value_to<int>(obj, "x");
    ASSERT_TRUE(ri);
    EXPECT_EQ(ri.value(), 7);

    auto rb = json::try_access_value_to<bool>(obj, "flag");
    ASSERT_TRUE(rb);
    EXPECT_TRUE(rb.value());
}

TEST(TryAccessValueTo, ObjectKeyMissing)
{
    const json::object obj{{"x", 1}};
    EXPECT_FALSE(json::try_access_value_to<int>(obj, "missing"));
}

TEST(TryAccessValueTo, ObjectKeyWrongType)
{
    const json::object obj{{"x", "not_a_number"}};
    EXPECT_FALSE(json::try_access_value_to<int>(obj, "x"));
}

// =====================================================================
// try_access_value_to — array + index
// =====================================================================

TEST(TryAccessValueTo, ArrayIndexFound)
{
    const json::array arr{10, 20, 30};
    auto r = json::try_access_value_to<int>(arr, 1);
    ASSERT_TRUE(r);
    EXPECT_EQ(r.value(), 20);
}

TEST(TryAccessValueTo, ArrayIndexOutOfRange)
{
    const json::array arr{1, 2};
    EXPECT_FALSE(json::try_access_value_to<int>(arr, 5));
}

TEST(TryAccessValueTo, ArrayIndexWrongType)
{
    const json::array arr{"oops", 2};
    EXPECT_FALSE(json::try_access_value_to<int>(arr, 0));
}

// =====================================================================
// try_access_value_to — value + key (must be an object)
// =====================================================================

TEST(TryAccessValueTo, ValueKeyFound)
{
    const json::value jv = json::object{{"n", 99}};
    auto r = json::try_access_value_to<int>(jv, "n");
    ASSERT_TRUE(r);
    EXPECT_EQ(r.value(), 99);
}

TEST(TryAccessValueTo, ValueKeyNotObject)
{
    const json::value jv = json::array{1, 2};
    EXPECT_FALSE(json::try_access_value_to<int>(jv, "x"));
}

// =====================================================================
// try_access_value_to — value + index (must be an array)
// =====================================================================

TEST(TryAccessValueTo, ValueIndexFound)
{
    const json::value jv = json::array{5, 6, 7};
    auto r = json::try_access_value_to<int>(jv, size_t{2});
    ASSERT_TRUE(r);
    EXPECT_EQ(r.value(), 7);
}

TEST(TryAccessValueTo, ValueIndexNotArray)
{
    const json::value jv = json::object{{"a", 1}};
    EXPECT_FALSE(json::try_access_value_to<int>(jv, size_t{0}));
}

// =====================================================================
// value_or
// =====================================================================

TEST(ValueOr, ObjectKeyHit)
{
    const json::object obj{{"x", 42}};
    EXPECT_EQ(json::value_or<int>(obj, "x", -1), 42);
}

TEST(ValueOr, ObjectKeyMiss)
{
    EXPECT_EQ(json::value_or<int>(json::object{}, "x", -1), -1);
}

TEST(ValueOr, ArrayIndexHit)
{
    const json::array arr{10, 20};
    EXPECT_EQ(json::value_or<int>(arr, size_t{1}, -1), 20);
}

TEST(ValueOr, ArrayIndexMiss)
{
    EXPECT_EQ(json::value_or<int>(json::array{}, size_t{0}, -1), -1);
}

TEST(ValueOr, ValueKeyHit)
{
    const json::value jv = json::object{{"y", 7}};
    EXPECT_EQ(json::value_or<int>(jv, "y", -1), 7);
}

TEST(ValueOr, ValueKeyMiss)
{
    EXPECT_EQ(json::value_or<int>(json::value{json::object{}}, "y", -1), -1);
}

TEST(ValueOr, ValueIndexHit)
{
    const json::value jv = json::array{1, 2, 3};
    EXPECT_EQ(json::value_or<int>(jv, size_t{0}, -1), 1);
}

TEST(ValueOr, ValueIndexMiss)
{
    EXPECT_EQ(json::value_or<int>(json::value{json::array{}}, size_t{0}, -1), -1);
}

TEST(ValueOr, DirectValueHit)
{
    EXPECT_EQ(json::value_or<int>(json::value{99}, -1), 99);
}

TEST(ValueOr, DirectValueMiss)
{
    EXPECT_EQ(json::value_or<int>(json::value{"not_int"}, -1), -1);
}

// =====================================================================
// as_sardine_result / as_boost_json_result
// =====================================================================

TEST(ResultConversion, AsSardineResultSuccess)
{
    const json::result<int> jr = 42;
    auto sr = json::as_sardine_result(jr);
    ASSERT_TRUE(sr);
    EXPECT_EQ(sr.value(), 42);
}

TEST(ResultConversion, AsSardineResultError)
{
    // Produce a json::result<int> error via a type mismatch.
    const json::result<int> jr = json::bj::try_value_to<int>(json::value{"oops"});
    ASSERT_FALSE(jr);
    auto sr = json::as_sardine_result(jr);
    EXPECT_FALSE(sr);
}


// =====================================================================
// convert_and_call — default converter (try_value_to)
// =====================================================================

// All arguments deserialized from the array.
TEST(ConvertAndCall, AllArgsFromArray)
{
    auto fn = [](int a, int b) { return a + b; };
    const json::array arr{3, 4};
    auto r = json::convert_and_call(fn, arr);
    ASSERT_TRUE(r);
    EXPECT_EQ(r.value(), 7);
}

// fn returns a result<T> directly — convert_and_call must not double-wrap.
TEST(ConvertAndCall, FunctionReturningResult)
{
    auto fn = [](int a, int b) -> sardine::result<int> { return a * b; };
    const json::array arr{3, 4};
    auto r = json::convert_and_call(fn, arr);
    ASSERT_TRUE(r);
    EXPECT_EQ(r.value(), 12);
}

// A leading "context" arg is pre-supplied; the rest come from the array.
TEST(ConvertAndCall, WithLeadingArgs)
{
    auto fn = [](const std::string& prefix, int a, int b) {
        return prefix + std::to_string(a + b);
    };
    const json::array arr{10, 20};
    auto r = json::convert_and_call(fn, arr, std::string("sum="));
    ASSERT_TRUE(r);
    EXPECT_EQ(r.value(), "sum=30");
}

// Array shorter than fn arity → error.
TEST(ConvertAndCall, ArityMismatchTooFew)
{
    auto fn = [](int a, int b) { return a + b; };
    auto r = json::convert_and_call(fn, json::array{1});
    EXPECT_FALSE(r);
}

// Array longer than fn arity → error.
TEST(ConvertAndCall, ArityMismatchTooMany)
{
    auto fn = [](int a) { return a; };
    auto r = json::convert_and_call(fn, json::array{1, 2, 3});
    EXPECT_FALSE(r);
}

// Wrong JSON type for one element — first error is propagated, fn is not called.
TEST(ConvertAndCall, ConversionFailurePropagates)
{
    bool called = false;
    auto fn = [&](int a, int b) { called = true; return a + b; };
    auto r = json::convert_and_call(fn, json::array{"not_an_int", 2});
    EXPECT_FALSE(r);
    EXPECT_FALSE(called);
}

// =====================================================================
// convert_and_call — custom converter
// =====================================================================

// Custom converter that multiplies every int by 2 before handing it to fn.
TEST(ConvertAndCall, CustomConverter)
{
    auto doubling = []<typename T>(const json::value& jv) -> sardine::result<T> {
        auto r = json::try_value_to<T>(jv);
        if constexpr (std::is_same_v<T, int>)
            if (r) return r.value() * 2;
        return r;
    };

    auto fn = [](int a, int b) { return a + b; };
    const json::array arr{3, 4};
    auto r = json::convert_and_call(fn, doubling, arr);
    ASSERT_TRUE(r);
    EXPECT_EQ(r.value(), 14);  // (3*2) + (4*2)
}

// Custom converter with a leading pre-supplied arg.
TEST(ConvertAndCall, CustomConverterWithLeadingArgs)
{
    auto identity = []<typename T>(const json::value& jv) -> sardine::result<T> {
        return json::try_value_to<T>(jv);
    };

    auto fn = [](const std::string& prefix, int a, int b) {
        return prefix + std::to_string(a + b);
    };
    const json::array arr{1, 2};
    auto r = json::convert_and_call(fn, identity, arr, std::string("result="));
    ASSERT_TRUE(r);
    EXPECT_EQ(r.value(), "result=3");
}

// Custom converter that fails → error propagated, fn not called.
TEST(ConvertAndCall, CustomConverterFailurePropagates)
{
    auto always_fail = []<typename T>(const json::value&) -> sardine::result<T> {
        return json::try_value_to<T>(json::value{"this_will_fail_for_int"});
    };

    bool called = false;
    auto fn = [&](int a) { called = true; return a; };
    auto r = json::convert_and_call(fn, always_fail, json::array{1});
    EXPECT_FALSE(r);
    EXPECT_FALSE(called);
}

} // namespace
