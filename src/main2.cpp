#include <fmt/core.h>
#include <fmt/ranges.h>

#include <sardine/json.hpp>
#include <sardine/managed.hpp>
#include <sardine/region/host.hpp>
#include <sardine/url.hpp>

#include <sardine/buffer.hpp>

#include <numeric>

using namespace sardine;

struct Toto{
    int* a;
};

namespace sardine::managed::spe
{

    template<>
    struct managed_adaptor<Toto>
    {

        static auto create(managed_t shm, char_ptr_holder_t name) -> Toto {
            auto& seg = shm.segment_manager();

            return Toto(seg.construct<int>(name)());
        }

        static auto exist(managed_t shm, char_ptr_holder_t name) -> bool {
            auto& seg = shm.segment_manager();
            return seg.find<int>(name).first != 0;
        }

        static auto destroy(managed_t shm, char_ptr_holder_t name) -> bool {
            auto& seg = shm.segment_manager();
            return seg.destroy<int>(name);
        }

        static auto from_region(managed_t shm, span_b region) -> Toto {
            return Toto(reinterpret_cast<int*>(region.data()));
        }

        static auto region_of(const Toto& value) -> span_cb {
            return std::as_bytes(std::span{value.a, 1});
        }

    };

} // namespace sardine::managed::spe


// #define gpuErrchk(ans) { gpuAssert((ans), __FILE__, __LINE__); }
// inline void gpuAssert(cudaError_t code, const char *file, int line, bool abort=true)
// {
//    if (code != cudaSuccess)
//    {
//       fprintf(stderr,"GPUassert: %s %s %d\n", cudaGetErrorString(code), file, line);
//       if (abort) exit(code);
//    }
// }


struct A {
    int a;
    double b;
};

// namespace cuda::memory
// {

//     auto format_as(type_t t) {
//         switch (t) {
//             case host_ : return "host";
//             case device_ : return "device";
//             case array : return "array";
//             case managed_ : return "managed";
//             case non_cuda : return "non_cuda";
//         }
//         return "unknown";
//     }

// } // namespace cuda::memory


int main() {
    fmt::print("Hello, World!\n");

    struct shm_remove {
            shm_remove() {
                boost::interprocess::shared_memory_object::remove("test");
                boost::interprocess::shared_memory_object::remove("mem");
            }
            ~shm_remove(){
                boost::interprocess::shared_memory_object::remove("test");
                boost::interprocess::shared_memory_object::remove("mem");
            }
    } remover;

    // create managed shared memory
    auto managed = managed::create("test", 1024*1024);
    auto host_region = region::host::create("mem", 1024*1024);

    auto offset = 12 * sizeof(float);

    auto host_view = host_region.subspan(0, offset);
    auto index_view = emu::as_t<std::size_t>(host_region.subspan(offset, sizeof(size_t)));

    {
        auto memory = host_region.subspan(0, 4 * 5 * sizeof(float));

        auto s = emu::as_t<float>(memory);

        fmt::print("host memory: {}\n", emu::info(s));

        // fill s with a range
        std::iota(s.begin(), s.end(), 0.f);

        //creating mdspan
        auto mdspan = emu::mdspan_2d<float>(s.data(), 4, 5);

        fmt::print("mdspan: {} @ {}\n", emu::info(mdspan), fmt::ptr(mdspan.data_handle()));

        auto u = url_of(mdspan).value();

        fmt::print("url of mdspan: {}\n", u);

        auto mdspan2_res = from_url<emu::mdspan_2d<float>>(u);

        if (mdspan2_res) {
            auto mdspan2 = mdspan2_res.value();
            fmt::print("mdspan2: {} @ {}\n", emu::info(mdspan2), fmt::ptr(mdspan2.data_handle()));
        } else
            fmt::print("mdspan2 error: {}\n", mdspan2_res.error());

    }



    {
        auto t = managed.create<Toto>("toto");
        int& ra = *(t.a);
        ra = 42;

        auto u = url_of(t).value();
        auto u_a = url_of(ra).value();

        fmt::print("url of t is {}\n", u);
        // box<Toto> v = box<Toto>::open(u).value();

        fmt::print("url of a is {}\n", u_a);
        auto box_res = box<int>::open(u_a);
        if (not box_res) {
            fmt::print("error: {}\n", box_res.error());
            return -1;
        }
        box<int> v_i = box_res.value();

        // fmt::print("v.view().a = {}\n", *(v.value.a));

        Toto t2 = from_url<Toto>(u).value();
        int& r = from_url<int&>(u_a).value();
        std::span<int> s = from_url<std::span<int>>(u_a).value();

        fmt::print("t2.a = {}\n", *(t2.a));
        fmt::print("s = {}\n", s);
    }

    {
        auto s = emu::as_t<float>(host_view);

        // fill s with a range
        std::iota(s.begin(), s.end(), 0.f);


        fmt::print("s: {}\n", s);

        auto u = url_of(s).value();
        fmt::print("url of span: {}\n", u);

        std::size_t& index = index_view.front();
        index = 0;

        auto index_url = sardine::url_of(index);
        if (not index_url) {
            fmt::print("error: {}\n", index_url.error());
            return -1;
        } else {
            fmt::print("url of index: {}\n", *index_url);
        }

        using namespace fmt::literals;
        auto json_str = fmt::format(R"(
            {{
                "buffer": {{
                    "index" : "{idx}",
                    "size" : 2,
                    "offset": 2,
                    "nb" : 3,
                    "policy" : "next"
                }},
                "extent" : [1, 2]
            }}
        )", "idx"_a = *index_url);

        fmt::print("json: {}\n", json_str);

        auto parameter = json_t::parse(json_str);




        auto s2 = from_url<std::span<float>>(u).value();

        fmt::print("s2: {}\n", s2);

        fmt::print("set s[0] = 42\n");

        s[0] = 42;

        fmt::print("s2: {}\n", s2);

        // auto value_span    = box<emu::span<float>>::open(u).value();

        fmt::print("create producer\n");
        auto prod = producer<emu::span<float>, host_ctx>::open(u, parameter); //.value();
        fmt::print("producer: {}\n", prod.has_value());

        auto producer_span = prod.value();
        // auto producer_mdspan = producer<emu::mdspan_2d<float>, host_ctx>::open(u, parameter).value();

        fmt::print("create consumer\n");
        fmt::print("url: {}\njson: {}\n", u, parameter);
        auto consumer_span = consumer<emu::span<float>, host_ctx>::open(u, parameter).value();

        host_ctx ctx;

        {
            auto vp = producer_span.view();
            auto vc = consumer_span.view();
        }

        fmt::print("producer_span 1: {}\n", producer_span);
        fmt::print("consumer_span 1: {}\n\n", consumer_span);
        producer_span.send(ctx);

        fmt::print("producer_span 1.5: {}\n", producer_span);
        fmt::print("consumer_span 1.5: {}\n\n", consumer_span);

        producer_span.send(ctx);
        producer_span.send(ctx);
        consumer_span.recv(ctx);

        fmt::print("producer_span 2: {}\n", producer_span);
        fmt::print("consumer_span 2: {}\n\n", consumer_span);

        producer_span.revert();
        consumer_span.revert();

        fmt::print("producer_span 3: {}\n", producer_span);
        fmt::print("consumer_span 3: {}\n\n", consumer_span);

    }

    fmt::print("\n\n");

    {
        auto s = managed.create<std::span<int>>("span", 10);

        auto u = managed::url_of(s).value();

        fmt::print("url of span: {}\n", u);

        auto producer_span = producer<emu::span<int>, host_ctx>::open(u);
        if (not producer_span) {
            fmt::print("error: {}\n", producer_span.error());
            return -1;
        }

        fmt::print("producer_span: {}\n", *producer_span);



    }

    fmt::print("\n\n");

    {
        // create struct A in shared memory
        auto& a1 = managed.create<A>("A", 42);

        a1.b = 1e-3;

        {
            // generate url that point to a1
            auto url = url_of(a1);
            if (not url) {
                fmt::print("error: {}\n", url.error());
                return -1;
            }

            fmt::print("url of a: {}\n", *url);

            // open struct A from url.
            auto res = from_url<A&>(*url);
            if (not res) {
                fmt::print("error: {}\n", res.error());
                return -1;
            }
            A& a2 = res.value();

            fmt::print("a1: {}\n", fmt::ptr(&a1));
            fmt::print("a2: {}\n", fmt::ptr(&a2));
        }

        {
            // generate url that point to a1.a
            auto url = url_of(a1.b).value();

            fmt::print("url of a1.b: {}\n", url);

            // open int from url.
            double& b2 = from_url<double&>(url).value();

            fmt::print("a1.b: {} -> {}\n", fmt::ptr(&a1.b), a1.b);
            fmt::print("b2  : {} -> {}\n", fmt::ptr(&b2), b2);
        }
    }

    // // create json value
    // auto json_shm = managed.create<json_t>("json");

    // fmt::print("json exist {}\n", managed.exist<json_t>("json"));

    // {
    //     // adds a key-value pair to the object
    //     json_shm->try_emplace("pi", 3.141);

    //     auto pi_j = json_shm.at("pi");

    //     auto pi_u = *json::url_of(pi_j);

    //     fmt::print("pi url: {}\n", pi_u);

    //     auto pi2_j = from_url<json_t>(pi_u).value();
    //     auto pi = from_url<double>(pi_u).value();

    //     fmt::print("pi_j : {}@{}\n", pi_j, fmt::ptr(&(*pi_j)));
    //     fmt::print("pi2_j: {}@{}\n", pi2_j, fmt::ptr(&(*pi2_j)));
    //     fmt::print("pi: {}\n", pi);

    // }

    // {

    //     // create an url that points to the json value
    //     url u("json://test/json/1?/toto=123&/titi=mom#/pi");

    //     auto pi_v = box<double>::open(u, map_t::parse(R"(
    //         {
    //             "pi": 3.141,
    //             "toto": 42
    //         }
    //     )"));

    //     if (not pi_v) {
    //         fmt::print("error: {}\n", pi_v.error());
    //         return -1;
    //     }

    //     auto pi = pi_v.value();


    //     fmt::print("pi: {}\n", *pi);

    //     fmt::print("updating value to 42\n");
    //     *pi = 42;
    //     pi.send();

    //     fmt::print("json_shm: {}\n", json_shm);

    //     fmt::print("updating shm to 3.141\n");
    //     json_shm.at("pi") = 3.141;

    //     pi.recv();
    //     fmt::print("pi: {}\n", *pi);
    // }



}


























    //     auto device = ::cuda::device::current::get();
    //     auto device_2 = ::cuda::device::get(2);

    //     float* device_ptr_0 = nullptr;
    //     float* device_ptr_2 = nullptr;
    //     {
    //         cuda::device::current::set(device);

    //         gpuErrchk(cudaHostRegister(s.data(), s.size_bytes(), cudaHostRegisterMapped));

    //         gpuErrchk(cudaHostGetDevicePointer(&device_ptr_0, s.data(), 0));

    //         auto device_span = emu::cuda::span<float>(device_ptr_0, 5, emu::cuda::location::device(device.id()));

    //         float arr[] = {1, 2, 3, 4, 5};

    //         emu::cuda::copy(device_span.data(), arr, 5);

    //         device.synchronize();

    //         auto type = cuda::memory::type_of(device_span.data());

    //         cuda::device::current::set(device);
    //         auto pptr = cuda::memory::pointer::wrap(device_span.data());

    //         fmt::print("type: {}\n", type);
    //         fmt::print("host ptr: {}\ndevice ptr: {}\n", fmt::ptr(s.data()), fmt::ptr(device_span.data()));
    //         fmt::print("device: {}\ndevice ptr: {}\nhost ptr: {}\n", pptr.device().id(), fmt::ptr(pptr.get_for_device()), fmt::ptr(pptr.get_for_host()));

    //     }

    //     // unregister device_ptr_0
    //     gpuErrchk(cudaHostUnregister(device_ptr_0));

    //     {
    //         cuda::device::current::set(device_2);

    //         gpuErrchk(cudaHostRegister(s.data(), s.size_bytes(), cudaHostRegisterMapped));

    //         gpuErrchk(cudaHostGetDevicePointer(&device_ptr_2, s.data(), 0));

    //         auto device_span = emu::cuda::span<float>(device_ptr_2, 5, emu::cuda::location::device(device.id()));

    //         float arr[] = {1, 2, 3, 4, 5};

    //         emu::cuda::copy(device_span.data(), arr, 5);

    //         device.synchronize();

    //         auto type = cuda::memory::type_of(device_span.data());

    //         cuda::device::current::set(device);
    //         auto pptr = cuda::memory::pointer::wrap(device_span.data());

    //         fmt::print("type: {}\n", type);
    //         fmt::print("host ptr: {}\ndevice ptr: {}\n", fmt::ptr(s.data()), fmt::ptr(device_span.data()));
    //         fmt::print("device: {}\ndevice ptr: {}\nhost ptr: {}\n", pptr.device().id(), fmt::ptr(pptr.get_for_device()), fmt::ptr(pptr.get_for_host()));
    //     }
