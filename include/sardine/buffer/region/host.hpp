#pragma once

#include <sardine/view.hpp>
#include <sardine/buffer/base.hpp>
#include <sardine/buffer/adaptor.hpp>

#include <sardine/region/host.hpp>

namespace sardine::region::host
{

    /**
     * @brief A producer/consumer that uses a shared memory region as storage.
     *
     * Since producer and consumer are the same, we use the same struct for both.
     *
     */
    template<typename Ctx>
    struct producer_consumer
    {
        span_b shm_data;

        producer_consumer(span_b data)
            : shm_data(data)
        {}

        span_b view() {
            return shm_data;
        }

        void recv(Ctx&) {}
        void send(Ctx&) {}
        void revert() {}
    };

    template<typename Ctx>
    struct factory : sardine::buffer::interface::factory<Ctx>
    {
        span_b shm_data;
        map_t parameters;
        md_descriptor_impl md_descriptor;

        factory(span_b shm_data, map_t parameters, md_descriptor_impl md_descriptor)
            : shm_data(shm_data)
            , parameters(std::move(parameters))
            , md_descriptor(std::move(md_descriptor))
        {}

        std::span<const std::size_t> extents() const override { return md_descriptor.extents(); }
        bool is_strided() const override { return md_descriptor.is_strided(); }
        std::span<const std::size_t> strides() const override { return md_descriptor.strides(); }

        result< s_producer<Ctx> > create_producer() override {
            auto prod = producer_consumer<Ctx>{shm_data};
            if (parameters->contains("buffer")) {
                auto buffer_prod = buffer::circular_producer<Ctx, producer_consumer<Ctx>>{std::move(prod), parameters["buffer"]};

                return buffer::make_s_producer<Ctx>(std::move(buffer_prod));
            }
            return buffer::make_s_producer<Ctx>(std::move(prod));
        }

        result< s_consumer<Ctx> > create_consumer() override {
            auto cons = producer_consumer<Ctx>{shm_data};
            if (parameters->contains("buffer")) {
                auto buffer_cons = buffer::circular_consumer<Ctx, producer_consumer<Ctx>>{std::move(cons), parameters["buffer"]};

                return buffer::make_s_consumer<Ctx>(std::move(buffer_cons));
            }
            return buffer::make_s_consumer<Ctx>(std::move(cons));
        }

        static result< s_factory<Ctx> > create(url_view u, map_t parameters) {
            auto view = detail::from_url(u);
            if (not view) return emu::unexpected(view.error());

            auto md = make_md_descriptor(parameters);
            if (not md) return emu::unexpected(md.error());

            return std::make_shared<factory>(*view, std::move(parameters), *std::move(md));
        }
    };

} // namespace sardine::region::host
