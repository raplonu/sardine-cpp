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
        sardine::url u;

        producer_consumer(span_b data, sardine::url u)
            : shm_data(data)
            , u(std::move(u))
        {}

        span_b view() {
            return shm_data;
        }

        void recv(Ctx&) {}
        void send(Ctx&) {}
        void revert() {}
        url_view url() const { return u; }
    };

    template<typename Ctx>
    struct factory : sardine::buffer::interface::factory<Ctx>
    {
        span_b shm_data;
        map_t parameters;
        md_descriptor_impl md_descriptor;
        std::size_t element_size;
        url u;

        factory(span_b shm_data, map_t parameters, md_descriptor_impl md_descriptor, std::size_t element_size, url_view u)
            : shm_data(shm_data)
            , parameters(std::move(parameters))
            , md_descriptor(std::move(md_descriptor))
            , element_size(element_size)
            , u(u)
        {}

        std::span<const std::size_t> extents() const override { return md_descriptor.extents(); }
        bool is_strided() const override { return md_descriptor.is_strided(); }
        std::span<const std::size_t> strides() const override { return md_descriptor.strides(); }

        result< s_producer<Ctx> > create_producer() override {
            producer_consumer<Ctx> prod{shm_data, u};
            if (parameters->contains("buffer")) {
                buffer::circular_producer<Ctx, producer_consumer<Ctx>> buffer_prod{std::move(prod), parameters["buffer"], element_size};

                return buffer::make_s_producer<Ctx>(std::move(buffer_prod));
            }
            return buffer::make_s_producer<Ctx>(std::move(prod));
        }

        result< s_consumer<Ctx> > create_consumer() override {
            producer_consumer<Ctx> cons{shm_data, u};
            if (parameters->contains("buffer")) {
                buffer::circular_consumer<Ctx, producer_consumer<Ctx>> buffer_cons{std::move(cons), parameters["buffer"], element_size};

                return buffer::make_s_consumer<Ctx>(std::move(buffer_cons));
            }
            return buffer::make_s_consumer<Ctx>(std::move(cons));
        }

        static result< s_factory<Ctx> > create(url_view u, map_t parameters) {
            auto memory_h = detail::from_url(u);
            if (not memory_h) return emu::unexpected(memory_h.error());

            auto md = make_md_descriptor(parameters);
            if (not md) return emu::unexpected(md.error());

            return std::make_shared<factory>(memory_h->view, std::move(parameters), *std::move(md), memory_h->element_size, u);
        }
    };

} // namespace sardine::region::host
