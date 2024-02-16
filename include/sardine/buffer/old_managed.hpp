#pragma once

#include <sardine/view.hpp>
#include <sardine/buffer/base.hpp>
#include <sardine/buffer/adaptor.hpp>

#include <sardine/managed.hpp>

#include <emu/info.hpp>
#include <iostream>

namespace sardine::managed
{

    struct storage {
        span_b shm_data;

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
        using storage_t = managed::storage;
        using accessor_t = view_converter<T>;
        using element_type = typename accessor_t::element_type;

        storage_t storage;
        accessor_t accessor;
        map_t parameter; // try to avoid copy

        factory(span_b data, accessor_t accessor, map_t parameter)
            : storage(data)
            , accessor(std::move(accessor))
            , parameter(std::move(parameter))
        {}

        using box_t = sardine::box<T>;

        result<box_t> create_box() override {
            auto impl = box_impl<T, storage_t, accessor_t>{storage, accessor};

            return box_t::create(std::move(impl));
        }

        using producer_t = sardine::producer<T, host_ctx>;

        result<producer_t> create_producer() override {
            if (parameter->contains("buffer")) {
                auto buffer_storage = buffer_producer_adaptor<element_type, host_ctx, storage_t>{storage, parameter["buffer"]};

                return producer_t::create(producer{std::move(buffer_storage), accessor});
            } else
                return producer_t::create(producer{storage, accessor});
        }

        using consumer_t = sardine::consumer<T, host_ctx>;

        result<consumer_t> create_consumer() override {
            if (parameter->contains("buffer")) {
                auto buffer_storage = buffer_consumer_adaptor<element_type, host_ctx, storage_t>{storage, parameter["buffer"]};

                return consumer_t::create(consumer{std::move(buffer_storage), accessor});
            } else
                return consumer_t::create(consumer{storage, accessor});
        }

        using factory_t = sardine::factory<T>;

        static result<factory_t> create(url_view u, map_t parameter) {
            // Try to obtain the manged_area from the url.
            return detail::from_url(u).and_then([&](managed_area ma) -> result<factory_t> {
                // then try to obtain the view_converter from the parameter.
                return view_converter<T>::create(parameter).map([&](view_converter<T> accessor) -> factory_t {
                    // finally, create the factory.
                    return factory_t{std::make_shared<factory>(
                        ma.region, accessor, parameter
                    )};

                });
            });
        }

    };

} // namespace sardine::managed
