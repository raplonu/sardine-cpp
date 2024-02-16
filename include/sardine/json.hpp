#pragma once

#include <sardine/type.hpp>
#include <sardine/json/base.hpp>
#include <sardine/json/type.hpp>
#include <sardine/json/utility.hpp>
#include <sardine/managed.hpp>

#include <span>

namespace sardine::managed::spe
{

    template<>
    struct managed_adaptor<json_t>
    {

        static auto create(managed_t shm, char_ptr_holder_t name) -> json_t {
            auto& seg = shm.segment_manager();

            json::allocator alloc{json::allocator(&seg)};

            return json_t(seg.construct<json::impl_t>(name)(jsoncons::json_object_arg, alloc), alloc);
        }

        static auto exist(managed_t shm, char_ptr_holder_t name) -> bool {
            auto& seg = shm.segment_manager();
            return seg.find<json::impl_t>(name).first != 0;
        }

        static auto destroy(managed_t shm, char_ptr_holder_t name) -> bool {
            auto& seg = shm.segment_manager();
            return seg.destroy<json::impl_t>(name);
        }

        static auto from_region(managed_t shm, span_b region) -> json_t {
            auto& seg = shm.segment_manager();

            json::allocator alloc{&seg};

            return json_t(reinterpret_cast<json::impl_t*>(region.data()), alloc);
        }

        static auto region_of(const json_t& value) -> span_cb {
            return std::as_bytes(std::span{&(*value), 1});
        }

    };

} // namespace sardine::managed::spe

