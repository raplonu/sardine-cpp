#include <gtest/gtest.h>

#include <sardine/sardine.hpp>

#include <emu/test/device_test.hpp>
#include <emu/cuda.hpp>

namespace
{

    CUDA_TEST(CudaDevice, InprocCudaUrl) {

        auto u_s = cuda::memory::device::make_unique_span<int>(10);
        auto d_span = u_s.get();

        auto maybe_url = sardine::url_of(d_span);

        ASSERT_TRUE(maybe_url) << "Could not create url: " << maybe_url.error().message();

        auto maybe_d_span2 = sardine::from_url<std::span<int>>(*maybe_url);

        ASSERT_TRUE(maybe_d_span2) << "Could not open url: " << maybe_d_span2.error().message() << " url: " << maybe_url.value();

        auto d_span2 = maybe_d_span2.value();

        ASSERT_EQ(d_span2.size(), 10);
        ASSERT_EQ(d_span2.data(), d_span.data());

    }

}
