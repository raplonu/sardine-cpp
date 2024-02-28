#include <fmt/core.h>
#include <fmt/ranges.h>

// #include <sardine/json.hpp>
// #include <sardine/managed.hpp>
#include <sardine/region/host.hpp>
#include <sardine/url.hpp>
#include <sardine/utility.hpp>
#include <sardine/ring.hpp>
#include <sardine/buffer.hpp>

#include <numeric>
#include <memory_resource>

#include <boost/interprocess/shared_memory_object.hpp>

template <typename T = std::byte>
using pa = std::pmr::polymorphic_allocator<T>;

using std::span;
using emu::mdspan;

using namespace sardine;

void f0() {
    struct shm_remove {
        shm_remove() {
            sardine::remove("f1_counter"); sardine::remove("f1_mem");
        }
        ~shm_remove(){
            sardine::remove("f1_counter"); sardine::remove("f1_mem");
        }
    } remover;


    // buffer of 3 * 3 wfs of 128 * 128 pixels
    span buffer = emu::as_t<float>(region::host::create("f1_mem", 5*3*128*128*sizeof(float)));
    mdspan<float, emu::_4d> wfs(buffer.data(), 5, 3, 128, 128);

    // 5 * 3 * 128 * 128 = 245760
    // 245760 * 4 = 983040

    auto u = url_of(wfs); // host://f1_mem/0/983040/4?extent=[5,3,128,128]

    fmt::print("url: {}\n", u);

    std::size_t& counter = emu::as_t<std::size_t>(region::host::create("f1_counter", sizeof(std::size_t))).front();

    fmt::print("url of counter {}\n", url_of(counter)); // host://f1_counter/0/8/8?extent=[1]

    // create box from counter

    // ring::index idx(counter, /*buffer_nb= */ 5);

//     auto idx_url = url_of(idx); // url=host://f1_counter/0/8/8?exts=[1]&bnb=5&policy=next

//     auto buffer = ring::buffer::create(idx, wfs, ring::use_leading_dimension); // -> return a ring::buffer<mdspan<float, _3d>>

//     auto wfs_0 = submdbuffer(buffer, 0);
//     auto wfs_1 = submdbuffer(buffer, 1);
//     auto wfs_2 = submdbuffer(buffer, 2);

//     auto url_0 = url_of(wfs_0); // ring:///?url="host://f1_mem/0/983040/4?exts=[5,3,128,128]"&idxurl="index:///?url=host://f1_counter/0/8/8?exts=[1]"&offset=0&size=983040&stride=983040"
//     auto url_1 = url_of(wfs_1);
//     auto url_2 = url_of(wfs_2);

}


// void f0() {

//     // buffer of 3 * 3 wfs of 128 * 128 pixels
//     std::span buffer = emu::as_t<float>(region::host::create("f1_mem", 5*3*128*128*sizeof(float)));
//     mdspan<float, _4d> wfs(buffer, 5, 3, 128, 128);

//     // 5 * 3 * 128 * 128 = 245760
//     // 245760 * 4 = 983040

//     auto u = url_of(wfs); // host://f1_mem/0/983040/4?exts=[5, 3, 128, 128]

//     std::size_t& counter = emu::as_t<std::size_t>(region::host::create("f1_counter", sizeof(std::size_t))).front();

//     ring::index idx(counter, /*buffer_nb= */ 5);

//     auto idx_url = url_of(idx); // index:///?url=host://f1_counter/0/8/8?exts=[1]"

//     auto buffer = ring::buffer::create<mdspan<float, _3d>>(idx, u, /*offset= */ 0, /*size= */ 3*128*128, /*stride= */ 3*128*128); // -> return a ring::buffer<mdspan<float, _3d>>

//     auto wfs_0 = submdbuffer(buffer, 0);
//     auto wfs_1 = submdbuffer(buffer, 1);
//     auto wfs_2 = submdbuffer(buffer, 2);

//     auto url_0 = url_of(wfs_0);
//     auto url_1 = url_of(wfs_1);
//     auto url_2 = url_of(wfs_2);

// }

// void f0() {

//     // buffer of 3 * 3 wfs of 128 * 128 pixels
//     std::span wfs = emu::as_t<float>(region::host::create("f1_mem", 5*3*128*128*sizeof(float)));
//     // mdspan<float, _4d> wfs(buffer, 5, 3, 128, 128);

//     // 5 * 3 * 128 * 128 = 245760
//     // 245760 * 4 = 983040

//     auto u = url_of(wfs); // host://f1_mem/0/983040/4?exts=[245760]

//     std::size_t& counter = emu::as_t<std::size_t>(region::host::create("f1_counter", sizeof(std::size_t))).front();

//     ring::index idx(counter, /*buffer_nb= */ 5);

//     auto idx_url = url_of(idx); // index:///?url=host://f1_counter/0/8/8?exts=[1]"

//     auto buffer = ring::buffer::create<mdspan<float, _3d>>(idx, u, /*offset= */ 0, /*size= */ 3*128*128, /*stride= */ 3*128*128); // -> return a ring::buffer<mdspan<float, _3d>>
//     // if size(exts) == 1, then view = span(data, 3*128*128)

//     auto wfs_0 = submdbuffer(buffer, 0);
//     auto wfs_1 = submdbuffer(buffer, 1);
//     auto wfs_2 = submdbuffer(buffer, 2);

//     auto url_0 = url_of(wfs_0);
//     auto url_1 = url_of(wfs_1);
//     auto url_2 = url_of(wfs_2);

// }




// void f1() {

//     struct shm_remove {
//         using boost::interprocess::shared_memory_object::remove;
//         shm_remove() { remove("f1_test"); remove("f1_mem"); }
//         ~shm_remove(){ remove("f1_test"); remove("f1_mem"); }
//     } remover;


//     auto host_region = region::host::create("f1_mem", 1024*1024);
//     auto managed = managed::create("f1_test", 1024*1024);

//     // without fallback memory allocation on heap
//     std::pmr::monotonic_buffer_resource pool{host_region.data(), host_region.size(),
//                                              std::pmr::null_memory_resource()};

//     pa<float> float_alloc{&pool};
//     pa<std::size_t> size_t_alloc{float_alloc};

//     // Can be access using URL
//     std::span buffer(float_alloc.allocate(10), 10);

//     // Can be access using URL
//     std::size_t& counter = *size_t_alloc.allocate(1);

//     std::iota(buffer.being(), buffer.end(), 0.0f);
//     counter = 0;


//     sardine::ring::index idx(counter, /*nb= */ 5);

//     // sardine::producer<std::span<float>> producer(buffer, counter, /*size= */ 2, /*nb= */ 5, /*offset= */ 0);
//     // sardine::consumer<std::span<float>> consumer(buffer, counter, /*size= */ 2, /*nb= */ 5, /*offset= */ 0);

//     // both buffer and counter should be able to be json or other
//     auto url_1 = sardine::ring_buffer(buffer, counter, sardine::use_leading_dimension);
//     auto url_2 = sardine::ring_buffer(buffer, counter, /*size= */ 2, /*nb= */ 5, /*offset= */ 0);

//     auto prod = sardine::producer<std::span<float>>::create(url_1);
//     if (not prod) {
//         fmt::print("Failed to create producer: {}\n", prod.error());
//     }
//     fmt::print("Producer created: {}\n", *prod);

//     auto cons = sardine::consumer<std::span<float>>::create(url_1);
//     if (not cons) {
//         fmt::print("Failed to create consumer: {}\n", cons.error());
//     }
//     fmt::print("Consumer created: {}\n", *cons);

// }


// void f2() {

//     struct shm_remove {
//         using boost::interprocess::shared_memory_object::remove;
//         shm_remove() { remove("f2_test"); }
//         ~shm_remove(){ remove("f2_test"); }
//     } remover;

//     auto managed = managed::create("f2_test", 1024*1024);

//     // Can be access using URL
//     auto json_array = managed.create<json_t>("json", jsoncons::json_array_arg, jsoncons::semantic_tag::none);

//     // Can be access using URL
//     std::size_t& counter = managed.create<std::size_t>("counter", 0);

//     for (auto i = 0; i < 10; ++i) { json_array.emplace_back(i); }
//     counter = 0;


//     sardine::index idx(counter, /*size= */ 2, /*nb= */ 5, /*offset= */ 0);

//     // sardine::producer<std::span<float>> producer(buffer, counter, /*size= */ 2, /*nb= */ 5, /*offset= */ 0);
//     // sardine::consumer<std::span<float>> consumer(buffer, counter, /*size= */ 2, /*nb= */ 5, /*offset= */ 0);

//     auto url = /* should include buffer + counter info + float info */;

//     auto prod = sardine::producer<std::span<float>>::create(url);
//     if (not prod) {
//         fmt::print("Failed to create producer: {}\n", prod.error());
//     }
//     fmt::print("Producer created: {}\n", *prod);

//     auto cons = sardine::consumer<std::span<float>>::create(url);
//     if (not cons) {
//         fmt::print("Failed to create consumer: {}\n", cons.error());
//     }
//     fmt::print("Consumer created: {}\n", *cons);

// }

int main() {
    f0();

}
