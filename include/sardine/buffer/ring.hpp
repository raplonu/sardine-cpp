#pragma once

#include <sardine/type.hpp>
#include <sardine/type/json_fwd.hpp>
#include <sardine/sequenced.hpp>
#include <sardine/mapping_descriptor/default_mapping.hpp>
#include <sardine/cache.hpp>

// #include <sardine/concepts.hpp>
// #include <sardine/context.hpp>
// #include <sardine/buffer/base.hpp>
// #include <sardine/buffer/interface.hpp>
// #include <sardine/mapping.hpp>
// // #include <sardine/buffer/adaptor.hpp>
// #include <sardine/package/registry.hpp>
// #include <sardine/context.hpp>

namespace sardine::ring
{

    inline constexpr auto manifest_scheme = "ring";

    inline constexpr auto data_key       = "data";
    inline constexpr auto index_key      = "index";
    inline constexpr auto offset_key     = "offset";
    inline constexpr auto size_key       = "size";
    inline constexpr auto stride_key     = "stride";

    inline constexpr auto data_manifest_key = "data_manifest";
    inline constexpr auto index_manifest_key = "index_manifest";

    inline constexpr auto index_box_key  = "index_box";
    inline constexpr auto buffer_nb_key  = "buffer_nb";
    inline constexpr auto policy_key     = "policy";

    enum class next_policy {
        last, next, check_next
    };

    inline auto format_as(next_policy p) {
        switch (p) {
            case next_policy::last : return "last";
            case next_policy::next : return "next";
            case next_policy::check_next : return "check_next";
        }
        EMU_UNREACHABLE;
    }

    inline result< next_policy > parse_policy( string_view s) {
        if (s == "last") return next_policy::last;
        if (s == "next") return next_policy::next;
        if (s == "check_next") return next_policy::check_next;

        EMU_RETURN_UN_EC_LOG(errc::ring_manifest_invalid_policy,
            "Invalid policy: {}", s);
    }

    void tag_invoke( const json::value_from_tag&, json::value& jv, const next_policy& policy);

    json::result< next_policy > tag_invoke( const json::try_value_to_tag< next_policy >&, const json::value& jv );


    struct index
    {

        sequenced::box<size_t&> global_index; // move to 2 values to be able to detect full vs empty.
        size_t idx;
        size_t buffer_nb;
        next_policy policy;

        size_t save_index = {};

        index(sequenced::box<size_t&> global_index, size_t buffer_nb, next_policy policy);

        void incr_local();
        void decr_local();

        // check if the next index is available
        bool has_next(sequenced::context& ctx);

        void send(sequenced::context& ctx);
        void recv(sequenced::context& ctx);

        void revert_send(sequenced::context& ctx);
        void revert_recv(sequenced::context& ctx);

        static result<index> from_manifest(const json::object& manifest);

    };

    struct view_t
    {

        span_b shm_data;
        index idx;

        size_t size;   // size of the buffer
        size_t offset; // distance from the start of the buffer
        size_t stride; // distance between buffers


        view_t(span_b shm_data, index idx, size_t size, size_t offset, size_t stride)
            : shm_data(shm_data)
            , idx(std::move(idx))
            , size(size)
            , offset(offset)
            , stride((stride == std::dynamic_extent) ? size : stride)
        {}

        view_t(const view_t&) = default;

        span_b bytes() {
            return shm_data.subspan(idx.idx * stride + offset, size);
        }
    };

    struct producer : view_t, sequenced::interface::producer
    {

        using base_t = ring::view_t;

        producer(base_t view)
            : base_t(std::move(view))
        {
            // producer always set index to the next buffer.
            this->idx.incr_local();
        }

        void send(sequenced::context& ctx) override {
            idx.send(ctx);
        }

        void revert(sequenced::context& ctx) override {
            idx.revert_send(ctx);
        }

        span_b bytes() override { return base_t::bytes(); }

    };

    struct consumer : view_t, sequenced::interface::consumer
    {
        using base_t = ring::view_t;

        consumer(base_t view)
            : base_t(std::move(view))
        {}

        void recv(sequenced::context& ctx) override {
            idx.recv(ctx);
        }

        void revert(sequenced::context& ctx) override {
            idx.revert_recv(ctx);
        }

        span_b bytes() override { return base_t::bytes(); }

    };


    struct sequenced_package : sequenced::interface::package
    {
        span_b shm_data;
        default_mapping_descriptor mapping_;

        ring::producer prod;
        ring::consumer cons;

        capsule keep_alive;

        sequenced_package(
            span_b shm_data, default_mapping_descriptor mapping,
            index idx,
            size_t size, size_t offset, size_t stride,
            capsule&& capsule
        )
            : shm_data(shm_data)
            , mapping_(std::move(mapping))
            , prod(view_t(this->shm_data,           idx,  size, offset, stride))
            , cons(view_t(this->shm_data, std::move(idx), size, offset, stride))
            , keep_alive(std::move(capsule))
        {}

        const sardine::interface::mapping_descriptor& mapping() const override { return mapping_; }

        sequenced::interface::producer& producer() override { return prod; }
        sequenced::interface::consumer& consumer() override { return cons; }

    };

namespace manifest
{

    inline json::object create_index_manifest(json::object data, size_t buffer_nb, next_policy policy) {
        return json::object{
            {buffer_nb_key, buffer_nb},
            {policy_key, json::bj::value_from(policy)},
            {index_box_key, std::move(data)}
        };
    }


    inline json::object create_index_manifest(size_t buffer_nb, next_policy policy) {
        auto [_, data_manifest] = cache::request_with_manifest<size_t>(0);

        return json::object{
            {buffer_nb_key, buffer_nb},
            {policy_key, json::bj::value_from(policy)},
            {index_box_key, std::move(data_manifest)}
        };
    }

    inline json::object create_manifest(
        json::object data,
        json::object mapping,
        json::object index,
        size_t size, size_t offset, size_t stride
    ) {
        return json::object{
            {scheme_key, manifest_scheme},
            {data_manifest_key, std::move(data)},
            {mapping_key, std::move(mapping)},
            {index_manifest_key, std::move(index)},
            {data_key, json::object{
                {size_key, size},
                {offset_key, offset},
                {stride_key, stride}
            }}
        };
    }

} // namespace manifest

    template<typename MemoryFactory>
    struct ring_factory
    {
        MemoryFactory memory_factory;
        size_t buffer_nb;
        next_policy policy;
        optional<size_t> offset;
        optional<size_t> stride;

        ring_factory(MemoryFactory memory_factory, size_t buffer_nb, next_policy policy = next_policy::next, size_t offset = 0, size_t stride = std::dynamic_extent)
            : memory_factory(std::move(memory_factory))
            , buffer_nb(buffer_nb)
            , policy(policy)
            , offset(offset)
            , stride(stride)
        {}

        ring_factory(MemoryFactory memory_factory, size_t buffer_nb, next_policy policy = next_policy::next)
            : memory_factory(std::move(memory_factory))
            , buffer_nb(buffer_nb)
            , policy(policy)
            , offset(offset)
            , stride(stride)
        {}

        json::object operator()(const buffer::interface::mapping_descriptor& mapping) const {
            auto data_manifest = memory_factory(mapping);

            return json::object{
                {scheme_key, manifest_scheme},
                {data_manifest_key, std::move(data_manifest)},
                {buffer_nb_key, buffer_nb},
                {policy_key, json::bj::value_from(policy)},

            };
        }
    };

    template<typename MemoryFactory>
    ring_factory(MemoryFactory memory_factory, size_t buffer_nb, next_policy policy, size_t offset, size_t stride) -> ring_factory<MemoryFactory>;

} // namespace sardine::ring
