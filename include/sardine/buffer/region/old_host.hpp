#pragma once

#include <sardine/view.hpp>
#include <sardine/buffer/base.hpp>
#include <sardine/buffer/adaptor.hpp>

#include <sardine/region/host.hpp>


namespace sardine::region::host
{

    struct storage {
        view_b shm_data;

        auto view() {
            return shm_data;
        }

        void send(host_ctx&) {}
        void recv(host_ctx&) {}
        void revert() {}
    };

    template<typename T>
    struct factory : sardine::factory<T>::interface
    {
        using storage_t = host::storage;
        using accessor_t = view_converter<T>;
        using element_type = typename accessor_t::element_type;

        storage_t storage;
        accessor_t accessor;
        map_t parameter; // try to avoid copy

        factory(view_b data, accessor_t accessor, map_t parameter)
            : storage(data)
            , accessor(accessor)
            , parameter(parameter)
        {}

        using box_t = sardine::box<T>;

        result<box_t> create_box() override {
            auto impl = box_impl<T, storage_t, accessor_t>{std::move(storage), accessor};

            return box_t::create(impl);
        }

        using producer_t = sardine::producer<T, host_ctx>;

        result<producer_t> create_producer() override {
            if (parameter->contains("buffer")) {
                fmt::print("with buffer!\n");
                auto buffer_storage = buffer_producer_adaptor<element_type, host_ctx, storage_t>{std::move(storage), parameter["buffer"]};

                return producer_t::create(producer{std::move(buffer_storage), accessor});
            } else
                return producer_t::create(producer{std::move(storage), accessor});
        }

        using consumer_t = sardine::consumer<T, host_ctx>;

        result<consumer_t> create_consumer() override {
            if (parameter->contains("buffer")) {
                auto buffer_storage = buffer_consumer_adaptor<element_type, host_ctx, storage_t>{std::move(storage), parameter["buffer"]};

                return consumer_t::create(consumer{std::move(buffer_storage), accessor});
            } else
                return consumer_t::create(consumer{std::move(storage), accessor});

        }

        using factory_t = sardine::factory<T>;

        static result<factory_t> create(url_view u, map_t patch) {
            return detail::from_url(u).and_then([&](view_b view) {
                    return accessor_t::create(patch).map([&](auto accessor) {
                        return factory_t{std::make_shared<factory>(view, accessor, patch)};
                    });
                }
            );

        }

    };

} // namespace sardine::region::host
