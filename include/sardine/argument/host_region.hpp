#include <sardine/type/host_region.hpp>
#include <sardine/ipc/host_region.hpp>

#include <sardine/argument/base.hpp>

#include <span>

namespace sardine::argument::host_region
{

    template <typename T>
    struct Argument;

    template <typename T>
    struct Argument<std::span<T>> final : Interface<std::span<T>>
    {
        using impl_type = T;
        using base_type = T*;

        Argument(sardine::host_region r, params_ref params): s(as_span<T>(r, params))
        {}

        std::span<T> s;

        void recv(std::span<T> &value) override
        {
            value = s;
        }

        void send(const std::span<T> &) override
        {
            // do nothing.
        }
    };

    template <typename T>
    struct Argument<T*> final : Interface<T*>
    {
        using impl_type = T;
        using base_type = T*;

        Argument(sardine::host_region r, params_ref params): s(as_span<T>(r, params))
        {}

        std::span<T> s;

        void recv(base_type &value) override
        {
            value = s.data();
        }

        void send(const base_type &) override
        {
            // do nothing.
        }
    };

    template <typename T>
    std::unique_ptr<Interface<T>> instance(const url &u, sardine::json j)
    {
        auto& mapped_region = ipc::HostMappedRegionManager::instance().at(u.path());

        auto region = map(mapped_region);

        url cu = u;

        auto params = cu.params();

        std::size_t offset = 0;

        if (auto it = params.find("offset_byte"); it != params.end())
            offset = std::stoul((*it).value);

        std::size_t size = region.size - offset;

        if (auto it = params.find("size_byte"); it != params.end())
            size = std::stoul((*it).value);

        region = region.subregion(offset, size);

        return std::make_unique<Argument<T>>(region, params);
    }


} // namespace sardine::argument::host_region
