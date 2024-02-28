#pragma once

#include <sardine/view.hpp>
#include <sardine/buffer/base.hpp>
#include <sardine/buffer/adaptor.hpp>

#include <sardine/managed.hpp>

#include <emu/info.hpp>
#include <iostream>

namespace sardine::managed
{

    template<typename Ctx>
    struct producer_consumer {
        span_b shm_data;
        sardine::url u;

        auto view() {
            return shm_data;
        }

        void send(Ctx&) {}
        void recv(Ctx&) {}
        void revert() {}
        url_view url() { return u; }
    };


    template<typename Ctx>
    struct factory : sardine::buffer::interface::factory<Ctx>
    {
        span_b shm_data;
        map_t parameters;
        md_descriptor_impl md_descriptor;
        std::size_t element_size;
        sardine::url u;

        std::span<const std::size_t> extents() const override { return md_descriptor.extents(); }
        bool is_strided() const override { return md_descriptor.is_strided(); }
        std::span<const std::size_t> strides() const override { return md_descriptor.strides(); }

        factory(span_b shm_data, map_t parameters, md_descriptor_impl md_descriptor, std::size_t element_size, url_view u)
            : shm_data(shm_data)
            , parameters(std::move(parameters))
            , md_descriptor(std::move(md_descriptor))
            , element_size(element_size)
            , u(u)
        {}

        result< s_producer<Ctx> > create_producer() override {
            auto prod = producer_consumer<Ctx>{shm_data, u};
            if (parameters->contains("buffer")) {
                auto buffer_prod = buffer::circular_producer<Ctx, producer_consumer<Ctx>>{std::move(prod), parameters["buffer"], element_size};

                return buffer::make_s_producer<Ctx>(std::move(buffer_prod));
            }
            return buffer::make_s_producer<Ctx>(std::move(prod));
        }

        result< s_consumer<Ctx> > create_consumer() override {
            auto cons = producer_consumer<Ctx>{shm_data, u};
            if (parameters->contains("buffer")) {
                auto buffer_cons = buffer::circular_consumer<Ctx, producer_consumer<Ctx>>{std::move(cons), parameters["buffer"], element_size};

                return buffer::make_s_consumer<Ctx>(std::move(buffer_cons));
            }
            return buffer::make_s_consumer<Ctx>(std::move(cons));
        }

        static result< s_factory<Ctx> > create(url_view u, map_t parameters) {
            auto ma = detail::from_url(u);
            if (not ma)  return emu::unexpected(ma.error());

            auto md = make_md_descriptor(parameters);
            if (not md) return emu::unexpected(md.error());

            return std::make_shared<factory>(ma->region, std::move(parameters), *std::move(md), ma->element_size, u);
        }

    };

} // namespace sardine::managed
