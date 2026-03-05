#include <sardine/buffer/ring.hpp>
#include <sardine/type/json.hpp>

#include <sardine/package/sequenced.hpp>
#include <sardine/package/memory.hpp>

namespace sardine::ring
{

    void tag_invoke( const json::value_from_tag&, json::value& jv, const next_policy& policy) {
        jv = format_as(policy);
    }

    json::result< next_policy > tag_invoke( const json::try_value_to_tag< next_policy >&, const json::value& jv ) {
        const auto& str = EMU_UNWRAP(jv.try_as_string());

        return EMU_UNWRAP_OR_RETURN_ERROR(parse_policy(str));
    }


    index::index(sequenced::box<size_t&> global_index, size_t buffer_nb, next_policy policy)
        : global_index(std::move(global_index))
        , idx(this->global_index.value)
        , buffer_nb(buffer_nb)
        , policy(policy)
    {}

    void index::incr_local() {
        idx = (idx + 1) % buffer_nb;
    }

    void index::decr_local() {
        idx = (idx == 0 ? buffer_nb : idx) - 1;
    }

    bool index::has_next(sequenced::context& ctx) {
        global_index.recv(ctx);
        return global_index.value != idx;
    }

    void index::send(sequenced::context& ctx) {
        save_index = global_index.value;
        global_index.value = idx;
        global_index.send(ctx);

        incr_local();
    }

    void index::recv(sequenced::context& ctx) {
        // Always recv just in case.
        save_index = global_index.value;
        global_index.recv(ctx);
        if (policy == next_policy::next) { // should we check if has_next ?
            incr_local();
        } else if (policy == next_policy::last){
                idx = global_index.value;
        } else { // policy == next_policy::check_next
            if (global_index.value != idx) {
                incr_local();
            }
        }

    }

    void index::revert_send(sequenced::context& ctx) {
        global_index.value = save_index;
        global_index.send(ctx);

        //TODO: check correctness
        decr_local();
    }

    void index::revert_recv(sequenced::context& ) {
        if (policy == next_policy::next) {
            decr_local();
        } else { // policy == next_policy::last
            idx = save_index;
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


    result<index> index::from_manifest(const json::object& manifest) {
        auto buffer_nb = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_LOG( manifest, buffer_nb_key, size_t,
            errc::ring_manifest_missing_buffer_nb,
            "Ring buffer manifest is missing 'buffer_nb' field or it is not a number in manifest: {}", manifest);

        auto policy = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_LOG( manifest, policy_key, next_policy,
            errc::ring_manifest_missing_policy,
            "Ring buffer manifest is missing 'policy' field or it is not a string in manifest: {}", manifest);

        auto idx_manifest = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_LOG( manifest, index_box_key, json::object,
            errc::ring_manifest_missing_index,
            "Ring buffer manifest is missing 'index' field or it is not an object in manifest: {}", manifest);

        auto global_index = EMU_UNWRAP(sequenced::box<size_t&>::from_manifest(idx_manifest));

        return index(std::move(global_index), buffer_nb, policy);
    }

    result<sequenced::s_package> make_package( const json::object& manifest, const request_info& info) {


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

        auto data_manifest = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_LOG( manifest, data_manifest_key, json::object,
            errc::ring_manifest_missing_data,
            "Ring buffer manifest is missing 'data' field or it is not an object in manifest: {}", manifest);

        auto idx_manifest = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO_LOG( manifest, index_manifest_key, json::object,
            errc::ring_manifest_missing_index,
            "Ring buffer manifest is missing 'index' field or it is not an object in manifest: {}", manifest);

        auto s_pkg = EMU_UNWRAP(memory::manifest_to_memory_package(data_manifest, info));
        auto mapping = SARDINE_JSON_UNWRAP_TRY_ACCESS_VALUE_TO(manifest, mapping_key, default_mapping_descriptor);
        auto idx = EMU_UNWRAP(index::from_manifest(idx_manifest));

        auto bytes = s_pkg->bytes();

        return std::make_shared<sequenced_package>(bytes, std::move(mapping), std::move(idx), size, offset, stride, emu::capsule(std::move(s_pkg)));
    }

} // namespace sardine::ring

SARDINE_REGISTER_SEQUENCED_PACKAGE_FACTORY(
    ring_memory_package,
    sardine::ring::manifest_scheme,
    sardine::ring::make_package
);
