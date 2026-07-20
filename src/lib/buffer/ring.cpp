#include <sardine/ring.hpp>
#include <sardine/type/json.hpp>
#include <sardine/sequenced/package.hpp>
#include <sardine/memory/package.hpp>
#include <sardine/memory.hpp>

namespace sardine::ring
{

    void tag_invoke( const json::value_from_tag&, json::value& jv, const next_policy& policy) {
        jv = format_as(policy);
    }

    json::result< next_policy > tag_invoke( const json::try_value_to_tag< next_policy >&, const json::value& jv ) {
        const auto& str = EMU_UNWRAP(jv.try_as_string());

        return EMU_UNWRAP_OR_RETURN_ERROR(parse_policy(str));
    }


    index::index(size_t& global_index, size_t buffer_nb, next_policy policy)
        : global_index(&global_index)
        , idx(global_index)
        , buffer_nb(buffer_nb)
        , policy(policy)
    {}

    void index::incr_local() {
        idx = (idx + 1) % buffer_nb;
    }

    void index::decr_local() {
        idx = (idx == 0 ? buffer_nb : idx) - 1;
    }

    bool index::has_next() const {
        return *global_index != idx;
    }

    void index::send() {
        save_index_old = std::exchange(save_index_recent, *global_index);

        *global_index = idx;

        incr_local();
    }

    void index::recv() {
        // Always recv just in case.
        save_index_old = std::exchange(save_index_recent, *global_index);

        if (policy == next_policy::next) { // should we check if has_next ?
            incr_local();
        } else if (policy == next_policy::last){
                idx = *global_index;
        } else { // policy == next_policy::check_next
            if ( has_next() ) {
                incr_local();
            } else {
                EMU_DEBUG_LOGGER("No new data to recv, idx = {}, global_index = {}", idx, *global_index);
            }
        }

    }

    void index::revert_send() {
        *global_index = save_index_old;

        //TODO: check correctness
        decr_local();
    }

    void index::revert_recv() {
        if (policy == next_policy::next) {
            decr_local();
        } else { // policy == next_policy::last
            idx = save_index_old;
        }
    }

    // void tag_invoke( const value_from_tag&, json::value& json, const index& idx) {
    //     json = json::object{
    //         {"index", idx.global_index.url_of()},
    //         {buffer_nb_key, idx.buffer_nb},
    //         {policy_key, fmt::to_string(idx.policy)}
    //     };
    // }

    // result_for<index, json::value>::type tag_invoke( const try_value_to_tag< index >&, const json::value& json) {
    //     auto obj = json.as_object();
    //     if (not obj)
    //         return unexpected(errc::json_not_object);

    //     auto global_index = EMU_UNWRAP(box<size_t&>::open(obj->at("index")));

    //     auto buffer_nb = EMU_UNWRAP_OR_RETURN_UNEXPECTED(urls::try_parse_at<size_t>(*obj, buffer_nb_key),
    //                                                      errc::ring_manifest_missing_buffer_nb);

    //     auto opt_policy = urls::try_get_at(*obj, policy_key);
    //     EMU_TRUE_OR_RETURN_UN_EC(opt_policy, errc::ring_manifest_missing_policy);
    //     auto policy = parse_policy(*move(opt_policy));
    //     EMU_TRUE_OR_RETURN_ERROR(policy);

    //     return index(*global_index, *buffer_nb, *policy);
    // }


    result<index> index::from_manifest(memory::request<size_t&> req, size_t buffer_nb, next_policy policy) {

        return index(req.value, buffer_nb, policy);
    }

    // Single parser + builder for the ring scheme. Returns the concrete package;
    // the registration macro adapts it to the polymorphic interface, and the
    // reader lifts ring::detail::producer/consumer straight out of it.
    result<detail::package> make_package( sequenced::context& ctx, const json::object& manifest, const claim_info& info) {

        auto ring_manifest = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO(manifest, data_key, json::object);

        auto size = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_LOG( ring_manifest, size_key, size_t,
            errc::ring_manifest_missing_size,
            "Ring buffer manifest is missing 'size' field or it is not a number in manifest: {}", ring_manifest);

        auto offset = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_LOG( ring_manifest, offset_key, size_t,
            errc::ring_manifest_missing_offset,
            "Ring buffer manifest is missing 'offset' field or it is not a number in manifest: {}", ring_manifest);

        auto stride = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_LOG( ring_manifest, stride_key, size_t,
            errc::ring_manifest_missing_stride,
            "Ring buffer manifest is missing 'stride' field or it is not a number in manifest: {}", ring_manifest);

        auto payload_manifest = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_LOG( manifest, payload_key, json::object,
            errc::ring_manifest_missing_data,
            "Ring buffer manifest is missing 'data' field or it is not an object in manifest: {}", manifest);

        auto idx_manifest = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_LOG( manifest, index_manifest_key, json::array,
            errc::ring_manifest_missing_index,
            "Ring buffer manifest is missing 'index' field or it is not an array in manifest: {}", manifest);

        auto s_pkg = EMU_UNWRAP(memory::manifest_to_memory_package(payload_manifest, info));
        auto mapping = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO(manifest, mapping_key, default_mapping_descriptor);
        auto idx = EMU_UNWRAP(ctx.from_manifest<index>(idx_manifest));

        auto bytes = s_pkg->bytes();

        return detail::package(bytes, std::move(mapping), std::move(idx), size, offset, stride, capsule(std::move(s_pkg)));
    }

    result<detail::package> detail::package::from_manifest( sequenced::context& ctx, const json::object& manifest, const claim_info& info) {
        // The reader passes the full {scheme, data} object (as the poly path
        // does); make_package parses the data sub-object the registry would have
        // pre-extracted.
        auto data_manifest = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO(manifest, data_key, json::object);

        return make_package(ctx, data_manifest, info);
    }

} // namespace sardine::ring

SARDINE_REGISTER_SEQUENCED_PACKAGE_FACTORY(
    ring_memory_package,
    sardine::ring::manifest_scheme,
    sardine::ring::make_package
);
