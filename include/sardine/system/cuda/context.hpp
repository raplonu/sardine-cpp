#pragma once

#include <emu/cuda.h>

namespace sardin::cuda
{

    struct Context
    {

        ::cuda::device_t device;
        ::cuda::stream_t stream;

        Context(::cuda::device_t device): device(device), stream(::cuda::stream::create(device, false)) {}

        Context(::cuda::stream_t stream): device(stream.device()), stream(std::move(stream)) {}

        Context(const Context & o);

        void log(std::string msg) {
            // procinfo.write_st_msg(msg);
        }
    };

} // namespace sardin::cuda
