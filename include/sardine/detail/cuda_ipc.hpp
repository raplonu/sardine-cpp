#pragma once

#include <emu/cuda.h>
#include <emu/scoped.h>

namespace sardine::cuda::ipc
{

    struct handle_t;

namespace handle
{
    using id_t = cudaIpcMemHandle_t;

namespace detail
{
        id_t create();

        void destroy(id_t id);

        void* map(id_t id);

        struct Destroyer{
            void operator()(id_t id) const { destroy(id); }
        };

} // namespace detail

    using ScopedHandle = emu::scoped_t<const id_t, detail::Destroyer>;

} // namespace handle

    struct handle_t
    {
        handle_t();

        handle_t(handle::id_t id, bool owning);

        handle_t(const handle_t &) = delete;

        handle_t& operator=(const handle_t &) = delete;

        void* map() const {
            return detail::map(id);
        }

        std::size_t size() const {
            return size;
        }

        ::cuda::device::id_t device_id() const {
            return device_id;
        }

        handle::id_t id;
        std::size_t size;
        ::cuda::device::id_t device_id;
    };

} // namespace sardine::cuda::ipc
