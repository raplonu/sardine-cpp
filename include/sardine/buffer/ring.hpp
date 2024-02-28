#pragma once

namespace sardine::ring
{


    template<typename Ctx>
    struct producer : buffer<s_producer> {

        producer(s_producer impl, map_t parameter, std::size_t element_size)
            : impl  (std::move(impl))
            , idx (parameter, element_size)
        {
            // Set the index to the next position for writing.
            idx.incr_local();
        }

        index idx;

        span_b view() { return impl->view().subspan(offset, stride * idx.local_index); }

        void send(Ctx& ctx) {
            // order does not matter here.
            idx.send();
            impl->send(ctx);
        }

        void revert() {
            idx.revert_send();
        }

        // url_view url() {
        //     return impl->url();
        // }

    };

    template<typename Ctx>
    struct consumer : buffer<s_consumer> {

        consumer(s_consumer impl, map_t parameter, std::size_t element_size)
            : impl  (std::move(impl))
            , idx (parameter, element_size)
        {}

        index idx;

        span_b view() { return impl->view().subspan(offset, stride * idx.local_index); }

        void recv(Ctx& ctx) {
            // order does not matter here.
            idx.recv();
            impl->recv(ctx);
        }

        void revert() {
            idx.revert_recv();
        }

        // url_view url() {
        //     return impl->url();
        // }

    };


    template<typename T, typename Ctx>
    struct factory : sardine::buffer::interface::factory<Ctx>
    {


        sardine::factory data_factory;
        sardine::factory index_factory;
        map_t parameters;
        md_descriptor_impl md_descriptor;

        factory(json_t json, map_t parameters, md_descriptor_impl md_descriptor)
            : factory(json::url_of(json).value(), std::move(json), std::move(parameters), std::move(md_descriptor))
        {}

        std::span<const std::size_t> extents() const override { return md_descriptor.extents(); }
        bool is_strided() const override { return md_descriptor.is_strided(); }
        std::span<const std::size_t> strides() const override { return md_descriptor.strides(); }

        result< s_producer<Ctx> > create_producer() override {
            auto prod = producer_consumer<T>{storage};
            if (parameters->contains("buffer")) {
                auto buffer_prod = buffer::circular_producer<Ctx, producer_consumer<T> >{
                    std::move(prod), parameters["buffer"], sizeof(typename storage_t::value_type)
                };

                return buffer::make_s_producer<Ctx>(std::move(buffer_prod));
            }
            return buffer::make_s_producer<Ctx>(std::move(prod));
        }

        result< s_consumer<Ctx> > create_consumer() override {
            auto cons = producer_consumer<T>{storage};
            if (parameters->contains("buffer")) {
                auto buffer_cons = buffer::circular_consumer<Ctx, producer_consumer<T> >{
                    std::move(cons), parameters["buffer"], sizeof(typename storage_t::value_type)
                };

                return buffer::make_s_consumer<Ctx>(std::move(buffer_cons));
            }
            return buffer::make_s_consumer<Ctx>(std::move(cons));
        }

        using factory_t = sardine::factory<T, Ctx>;


        static result< s_factory<Ctx> > create(url_view u, map_t parameters) {
            if (paramaters->contains())
        }
    };


} // namespace sardine::ring
