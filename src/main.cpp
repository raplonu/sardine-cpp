// #include <sardine/ipc/shm_manager.hpp>
#include <sardine/argument.hpp>

#include <jsoncons/json.hpp>
// #include <jsoncons_ext/jsonpath/jsonpath.hpp>
#include <fmt/core.h>
#include <fmt/ostream.h>
#include <fmt/ranges.h>

#include <array>
#include <vector>
#include <span>

// #include <sardine/execution/taskflow/executor.hpp>

#include <sardine/ipc/json.hpp>

struct Toto
{
    float price;
    std::vector<int> list;
};

template <typename Json>
struct jsoncons::json_type_traits<Json, Toto>
{
    using allocator_type = typename Json::allocator_type;


    static bool is(const Json &j) noexcept
    {
        return j.is_object() and j.contains("price") and j.contains("list");
    }

    static Toto as(const Json &j)
    {
        return Toto{j.at("price").template as<float>(), j.at("list").template as<std::vector<int>>()};
    }

    static Json to_json(const Toto &t, const allocator_type &alloc = allocator_type())
    {
        Json j(json_object_arg, jsoncons::semantic_tag::none, alloc);
        j.insert_or_assign("price", t.price);
        j.insert_or_assign("list", t.list);
        return j;
    }
};

template<class CharT>
struct fmt::formatter<Toto, CharT> : formatter<std::string_view, CharT>
{
    template<class FormatContext>
    auto format(const Toto& t, FormatContext& ctx)
    {
        return formatter<std::string_view, CharT>::format(fmt::format("Toto(price={}, list={})", t.price, t.list), ctx);
    }
};


using namespace jsoncons; // for convenience
using namespace sardine; // for convenience

int main()
{

    fmt::print("Hello!\n");

    auto& manager = ipc::HostMappedRegionManager::instance();

    auto& region = manager.open_or_create("tata", 10000);

    auto arg = argument::create<int*>(url("hostregion:tata?offset_byte=4"));
    auto arg_span = argument::create<std::span<int>>(url("hostregion:tata?offset_byte=4&size=3"));


    int* ptr = reinterpret_cast<int*>( region.get_address()) + 1;

    *arg.value = 99;


    fmt::print("ptr = {}\n", *ptr);
    fmt::print("span = {}\n", arg_span.value);

    *arg.value = -1;

    fmt::print("ptr = {}\n", *ptr);
    fmt::print("span = {}\n", arg_span.value);

}

// int main()
// {


//     fmt::print("Hello world\n");

//     auto& manager = ipc::JsonManager::instance();



//     auto handle_json = manager.open_or_create("toto", 10000);
//     // auto handle_json_2 = manager.open_or_create("tata", 10000);

//     fmt::print("json      {}\n", *handle_json.json);

//     // handle_json_2.json->insert_or_assign("toto_ref", "shmjson:toto");


//     // // auto& handle_shm = manager.shm.at("toto");

//     // // auto& price = *handle_shm.find_or_construct<float>("price")(99.);

//     // handle_json.json->insert_or_assign("price", 8.95f);

//     // handle_json.json->try_emplace("list",
//     //     jsoncons::json_array_arg, jsoncons::semantic_tag::none, handle_json.alloc);


//     // auto& l = handle_json.json->at("list");

//     // l.clear();

//     // l.push_back(1);
//     // l.push_back(2);
//     // l.push_back(3);

//     // fmt::print("json      {}\n", *handle_json.json);

//     // Argument<Toto> list_arg (url("shmjson:tata#/toto_ref"));

//     // list_arg.recv();

//     // fmt::print("list arg {}\n", list_arg.value);


//     // fmt::print("json      {}\n", *handle_json.json);

// }
