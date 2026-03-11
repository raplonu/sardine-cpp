#include <sardine/utility/sync/spin_lock.hpp>
#include <sardine/type/json.hpp>

namespace sardine::sync
{
    // void tag_invoke( const value_from_tag&, json::value& json, const SpinLock& sl) {
    //     auto state_url = sardine::url_of_or_throw(*sl.state);

    //     json = {
    //         {"url", state_url},
    //         {"sleep", sl.sleep}
    //     };
    // }

    // result_for<SpinLock, json::value>::type tag_invoke( const try_value_to_tag< SpinLock >&, const json::value& json) {
    //     if (not json.is_object())
    //         return make_error_code( std::errc::invalid_argument );

    //     auto obj = json.as_object();

    //     auto maybe_sleep = json::try_at<bool>(obj, "sleep");
    //     if (not maybe_sleep) {
    //         EMU_COLD_LOGGER("json '{}' field 'sleep' is missing or is not a boolean", obj);
    //         return maybe_sleep.error();
    //     }

    //     auto maybe_url = json::try_at<url_view>(obj, "url");
    //     if (not maybe_url) {
    //         EMU_COLD_LOGGER("json '{}' field 'url' is missing or is not a url", obj);
    //         return maybe_url.error();
    //     }

    //     auto maybe_state = sardine::from_url<lock_state&>(*maybe_url);
    //     if (not maybe_state) {
    //         EMU_COLD_LOGGER("url '{}' does not represent a 'lock_state'", *maybe_url);
    //         return maybe_state.error();
    //     }

    //     lock_state& state = *maybe_state;

    //     return SpinLock{&state, *maybe_sleep};
    // }

    json::array ManagedSpinLock::make_manifest(const memory_factory_base& factory, bool sleep) {
        return {factory.make_manifest(make_mapping_descriptor<lock_state>()), json::bj::value_from(sleep)};
    }

    result<ManagedSpinLock> ManagedSpinLock::from_manifest(const json::object& value_manifest, bool sleep) {
        auto [ref, pkg] = EMU_UNWRAP(detail::from_manifest<lock_state&>(value_manifest));

        return ManagedSpinLock(
            SpinLock{&ref, sleep},
            emu::capsule(std::move(pkg))
        );
    }

} // namespace sardine::sync
