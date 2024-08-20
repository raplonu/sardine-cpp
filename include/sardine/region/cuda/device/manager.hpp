#pragma once

#include <sardine/type.hpp>
#include <sardine/region/cuda/device/utility.hpp>

#include <emu/cuda.hpp>

#include <emu/cstring_view.hpp>
#include <emu/unordered_map.hpp>

#include <unordered_set>

namespace sardine::region::cuda::device
{

    struct manager : protected emu::unordered_map<string, handle>
    {
        using base = emu::unordered_map<string, handle>;

        static manager &instance();

    private:
        manager() = default;

        // This pool is used to keep the device memory alive.
        // There is no way to attach a device memory to a persistent file like shared memory.
        std::unordered_set<emu::capsule> pool;

    public:
        manager(const manager &) = delete;
        manager(manager &&) = delete;

        span_b open(string name);
        span_b create(string name, size_t size, device_t device);
        // open_or_create is not supported for device regions.
        // It is because it's not possible to know if the region was created or opened.
        // and so, it is not possible to know if the device memory was allocated or not.

        // Actully, maybe we can do it by trying to open the region, and if it fails, create it.
        // But it could produce data race.
        // span_b open_or_create(string name, size_t size, int device_id) = delete;

        span_b at(cstring_view name);

        optional<shm_handle> find_handle(const byte* ptr);

        void clear() {
            pool.clear();
        }

    };

} // namespace sardine::region::cuda::device
