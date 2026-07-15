#pragma once

#include <sardine/type.hpp>
#include <sardine/type/json_fwd.hpp>
#include <sardine/sequenced.hpp>
#include <sardine/memory.hpp>
#include <sardine/memory/factory.hpp>
#include <sardine/mapping_descriptor/interface.hpp>
#include <sardine/mapping_descriptor/default_mapping.hpp>
#include <sardine/region/cache.hpp>
#include <sardine/region/managed.hpp>

#include <functional>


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

    inline constexpr auto payload_key = "payload";


    inline constexpr auto index_key      = "index";
    inline constexpr auto offset_key     = "offset";
    inline constexpr auto size_key       = "size";
    inline constexpr auto stride_key     = "stride";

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

        size_t* global_index; // move to 2 values to be able to detect full vs empty.
        size_t idx;
        size_t buffer_nb;
        next_policy policy;

        size_t save_index_recent = {};
        size_t save_index_old    = {};

        index(size_t& global_index, size_t buffer_nb, next_policy policy = next_policy::next);

        void incr_local();
        void decr_local();

        // check if the next index is available
        bool has_next() const;

        void send();
        void recv();

        void revert_send();
        void revert_recv();

        static result<index> from_manifest(memory::request<size_t&> req, size_t buffer_nb, next_policy policy);

        static json::array make_manifest(const memory::issuer& issuer, size_t buffer_nb, next_policy policy = next_policy::next) {
            return {
                issuer.make_manifest(make_mapping_descriptor<size_t>()),
                buffer_nb,
                json::bj::value_from(policy)
            };
        }

    };

    struct view
    {

        span_b shm_data;
        index idx;

        size_t size;   // size of the buffer
        size_t offset; // distance from the start of the buffer
        size_t stride; // distance between buffers


        view(span_b shm_data, index idx, size_t size, size_t offset, size_t stride)
            : shm_data(shm_data)
            , idx(std::move(idx))
            , size(size)
            , offset(offset)
            , stride((stride == std::dynamic_extent) ? size : stride)
        {}

        view(const view&) = default;

        span_b bytes() const {
            return shm_data.subspan(idx.idx * stride + offset, size);
        }
    };

namespace detail
{

    struct producer : view, sequenced::interface::producer
    {

        using base_t = ring::view;

        producer(base_t view)
            : base_t(std::move(view))
        {
            // producer always set index to the next buffer.
            this->idx.incr_local();
        }

        void send(sequenced::context& /* ctx */) override {
            idx.send();
        }

        void revert(sequenced::context& /* ctx */) override {
            idx.revert_send();
        }

        span_b bytes() const override { return base_t::bytes(); }

    };

    struct consumer : view, sequenced::interface::consumer
    {
        using base_t = ring::view;

        consumer(base_t view)
            : base_t(std::move(view))
        {}

        void recv(sequenced::context& /* ctx */) override {
            idx.recv();
        }

        void revert(sequenced::context& /* ctx */) override {
            idx.revert_recv();
        }

        span_b bytes() const override { return base_t::bytes(); }

    };

} // namespace detail


    // Concrete package: owns the two concrete endpoints and the mapping, and
    // hands them out by their concrete type. The registration macro adapts it to
    // interface::package (via buffer::interface_package) for the polymorphic path.
    struct package
    {
        using context_type = sequenced::context;

        span_b shm_data;
        default_mapping_descriptor mapping_;

        detail::producer prod;
        detail::consumer cons;

        capsule keep_alive;

        package(
            span_b shm_data, default_mapping_descriptor mapping,
            index idx,
            size_t size, size_t offset, size_t stride,
            capsule&& capsule
        )
            : shm_data(shm_data)
            , mapping_(std::move(mapping))
            , prod(view(this->shm_data,           idx,  size, offset, stride))
            , cons(view(this->shm_data, std::move(idx), size, offset, stride))
            , keep_alive(std::move(capsule))
        {}

        const sardine::interface::mapping_descriptor& mapping() const { return mapping_; }

        detail::producer& producer() { return prod; }
        detail::consumer& consumer() { return cons; }

        // package_type entry point used by the reader: resolve the ring package
        // directly from a manifest (no registry, no downcast).
        static result<package> from_manifest(sequenced::context& ctx, const json::object& manifest, const claim_info& info);

    };

    // The concrete traits bundle: one type selects the ring producer/consumer/box
    // triad, e.g. ring::producer<int&>.
    struct traits
    {
        using context_type = sequenced::context;
        using package_type  = ring::package;
        using producer      = ring::detail::producer;
        using consumer      = ring::detail::consumer;
    };

    // Public, statically-typed spellings of the ring triad.
    template<typename T>
    using producer = sequenced::detail::producer<T, ring::traits>;

    template<typename T>
    using consumer = sequenced::detail::consumer<T, ring::traits>;

    template<typename T>
    using box = sequenced::detail::box<T, ring::traits>;

    struct ring_issuer : sequenced::issuer
    {
        // Produces the payload sub-manifest given the total byte size, which is only
        // known at manifest time. The concrete payload issuer is captured by value, so
        // a ring_issuer owns everything it needs and callers can pass a temporary issuer
        // without worrying about its lifetime.
        std::function<json::object(size_t total_byte_size)> make_payload;
        json::array idx_manifest;
        size_t buffer_nb;
        size_t offset;
        size_t stride;

        template<typename MemoryIssuer>
        ring_issuer(
            MemoryIssuer payload_issuer,
            json::array idx_manifest,
            size_t buffer_nb,
            size_t offset = 0,
            size_t stride = std::dynamic_extent
        )
            : make_payload(make_payload_fn(std::move(payload_issuer)))
            , idx_manifest(std::move(idx_manifest))
            , buffer_nb(buffer_nb)
            , offset(offset)
            , stride(stride)
        {}

        template<typename MemoryIssuer>
        ring_issuer(
            MemoryIssuer payload_issuer,
            size_t buffer_nb,
            next_policy policy = next_policy::check_next,
            size_t offset = 0,
            size_t stride = std::dynamic_extent
        )
            : make_payload(make_payload_fn(std::move(payload_issuer)))
            , idx_manifest(ring::index::make_manifest(cache::cache_issuer(), buffer_nb, policy))
            , buffer_nb(buffer_nb)
            , offset(offset)
            , stride(stride)
        {}

        json::object make_data_manifest(const interface::mapping_descriptor& mapping) const override {
            auto byte_size = mapping.required_span_size() * mapping.item_size();
            auto total_byte_size = byte_size * buffer_nb;

            return json::object{
                {payload_key, make_payload(total_byte_size)},
                {mapping_key, sardine::manifest::create_mapping_manifest(mapping)},
                {index_manifest_key, idx_manifest},
                {data_key, json::object{
                    {size_key, byte_size},
                    {offset_key, offset},
                    {stride_key, stride}
                }}
            };
        }

    private:
        template<typename MemoryIssuer>
        static std::function<json::object(size_t)> make_payload_fn(MemoryIssuer payload_issuer) {
            return [payload_issuer = std::move(payload_issuer)] (size_t total_byte_size) {
                return json::object{
                    {scheme_key, payload_issuer.scheme()},
                    {data_key,   payload_issuer.make_data_manifest(total_byte_size)}
                };
            };
        }

    public:

        string_view scheme() const override {
            return ring::manifest_scheme;
        }

    };

} // namespace sardine::ring
