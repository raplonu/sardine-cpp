#pragma once

#include <sardine/mapping/base.hpp>
#include <sardine/buffer/interface.hpp>
#include <sardine/buffer/impl.hpp>

#include <sardine/region/host.hpp>

namespace sardine::region::host
{

    template<typename Ctx>
    struct factory : sardine::buffer::interface::factory<Ctx>
    {
        span_b shm_data;
        default_mapping_descriptor mapping_descriptor;
        url u;

        factory(span_b shm_data, default_mapping_descriptor mapping_descriptor, url_view u)
            : shm_data(shm_data)
            , mapping_descriptor(move(mapping_descriptor))
            , u(u)
        {}

        size_t                  offset()     const override { return mapping_descriptor.offset();     }
        std::span<const size_t> extents()    const override { return mapping_descriptor.extents();    }
        bool                    is_strided() const override { return mapping_descriptor.is_strided(); }
        std::span<const size_t> strides()    const override { return mapping_descriptor.strides();    }

        result< buffer::s_producer<Ctx> > create_producer() override {
            return buffer::make_s_producer<Ctx>(buffer::default_producer_consumer<Ctx>{shm_data, u});
        }

        result< buffer::s_consumer<Ctx> > create_consumer() override {
            return buffer::make_s_consumer<Ctx>(buffer::default_producer_consumer<Ctx>{shm_data, u});
        }

        static result< buffer::s_factory<Ctx> > create(url_view u, device_type_t requested_device_type) {
            auto memory_h = bytes_from_url(u);
            EMU_TRUE_OR_RETURN_ERROR(memory_h);

            auto md = make_mapping_descriptor(u.params());
            EMU_TRUE_OR_RETURN_ERROR(md);

            return std::make_shared<factory>(*memory_h, *move(md), u);
        }
    };

} // namespace sardine::region::host
