#include <sardine/buffer/host.hpp>

namespace sardine::buffer::host
{

    result<std::shared_ptr<producer::interface>> producer::interface::open(url_view u) {
        auto scheme = u.scheme();
        if (scheme == region::host::url_scheme)
            return region::host::producer::interface::open(u);
        else
            return emu::unexpected("scheme not supported");
    }

    result<producer> producer::open(url_view u) {
        return interface::open(u).map([](auto&& impl) {
            return producer{std::move(impl)};
        });
    }

    result<std::shared_ptr<consumer::interface>> consumer::interface::open(url_view u) {
        return emu::unexpected("not implemented");
    }

    result<consumer> consumer::open(url_view u) {
        return interface::open(u).map([](auto&& impl) {
            return consumer{std::move(impl)};
        });
    }

} // namespace sardine::buffer::host
