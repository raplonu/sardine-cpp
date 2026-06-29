#include <gtest/gtest.h>
#include <config.hpp>

#include <sardine/region/managed.hpp>

struct MyStruct {
    int* ptr;
};

namespace managed = sardine::region::managed;

template<>
struct managed::spe::managed_adaptor<MyStruct> : default_managed_adaptor<MyStruct> {
    static auto create(sardine::region::managed_t& shm, char_ptr_holder_t name, int init_value) -> MyStruct {
        auto& seg = shm.segment_manager();

        auto ptr = seg.construct<int>(name)(init_value);

        return {ptr};
    }

    static auto exist(const sardine::region::managed_t& shm, char_ptr_holder_t name) -> bool {
        auto& seg = shm.segment_manager();
        return seg.find<int>(name).first != 0;
    }

    static auto destroy(sardine::region::managed_t& shm, char_ptr_holder_t name) -> bool {
        auto& seg = shm.segment_manager();

        return seg.destroy<int>(name);
    }

    static auto from_region(const sardine::region::managed_t& /* shm */, span_b region) -> MyStruct {

        auto ptr = reinterpret_cast<int*>(region.data());

        return {ptr};
    }

    static auto region_of(MyStruct value) -> span_cb {
        return std::as_bytes(std::span{value.ptr, 1});
    }

};


namespace
{

    TEST(ManagedTest, CreateManaged)
    {
        constexpr auto shm_name = "ManagedTest.CreateManaged";
        auto _ = sardine_test::shm_remover(shm_name);

        auto managed = managed::create(shm_name, 1024*1024);

        ASSERT_EQ(managed.shm().get_size(), 1024*1024);

        auto managed_2 = managed::open(shm_name);

        ASSERT_EQ(&managed_2.shm(), &managed.shm());
    }

    TEST(ManagedTest, ScalarTest) {
        constexpr auto shm_name = "ManagedTest.ScalarTest";
        auto _ = sardine_test::shm_remover(shm_name);

        auto managed = managed::open_or_create(shm_name, 1024*1024);

        auto& scalar = managed.force_create<int>("scalar", 42);

        ASSERT_EQ(scalar, 42);

        auto& scalar_2 = managed.open<int>("scalar");

        ASSERT_EQ(scalar_2, 42);

        scalar_2 = 43;

        ASSERT_EQ(scalar, 43);

    }

    TEST(ManagedTest, SpanTest) {
        constexpr auto shm_name = "ManagedTest.SpanTest";
        auto _ = sardine_test::shm_remover(shm_name);

        auto managed = managed::open_or_create(shm_name, 1024*1024);

        auto span = managed.force_create<std::span<int>>("span", 10);

        ASSERT_EQ(span.size(), 10);

        auto span_2 = managed.open<std::span<int>>("span");

        ASSERT_EQ(span_2.size(), 10);

        span_2[0] = 42;

        ASSERT_EQ(span[0], 42);

    }

    TEST(ManagedTest, CustomTypeTest) {
        constexpr auto shm_name = "ManagedTest.CustomTypeTest";
        auto _ = sardine_test::shm_remover(shm_name);

        auto managed = managed::open_or_create(shm_name, 1024*1024);

        auto my_struct = managed.force_create<MyStruct>("my_struct", 42);

        ASSERT_EQ(*my_struct.ptr, 42);

        auto my_struct_2 = managed.open<MyStruct>("my_struct");

        ASSERT_EQ(*my_struct_2.ptr, 42);

        *my_struct_2.ptr = 43;

        ASSERT_EQ(*my_struct.ptr, 43);

    }

    TEST(ManagedTest, SimpleMultiProcessTest) {
        constexpr auto shm_name = "ManagedTest.SimpleMultiProcessTest";
        auto _ = sardine_test::shm_remover(shm_name);

        auto managed = managed::open_or_create(shm_name, 1024*1024);

        int& value = managed.force_create<int>("value", 42);

        EXPECT_EXIT({
            auto managed = managed::open(shm_name);

            int& value = managed.open<int>("value");

            EXPECT_EQ(value, 42);

            value = 43;

            std::exit(0);
        }, ::testing::ExitedWithCode(0), "");

        EXPECT_EQ(value, 43);
    }

    TEST(ManagedTest, CleanDestroyTest) {
        constexpr auto shm_name = "ManagedTest.CleanDestroyTest";
        auto _ = sardine_test::shm_remover(shm_name);

        auto managed = managed::open_or_create(shm_name, 1024*1024);

        auto free_space = managed.shm().get_free_memory();

        [[maybe_unused]] int& value = managed.force_create<int>("value_destroy", 42);

        [[maybe_unused]] auto span = managed.force_create<std::span<int>>("span_destroy", 10);

        using vector_t = managed::vector<int>;

        [[maybe_unused]] auto& vector = managed.force_create<vector_t>("vector_destroy", 10);

        ASSERT_EQ(vector.size(), 10);

        managed.destroy<int>("value_destroy");
        managed.destroy<std::span<int>>("span_destroy");
        managed.destroy<vector_t>("vector_destroy");

        EXPECT_EQ(managed.shm().get_free_memory(), free_space);

    }

} // namespace
