#include <sardine/utility/sync/barrier.hpp>
#include <sardine/url.hpp>

#include <emu/string.hpp>

namespace sardine::sync
{

    sardine::result<Waiter> Waiter::from_manifest(const json::object& manifest) {
        return sardine::from_url<Barrier&>(u).and_then([&](auto&& barrier) -> result<Waiter> {
            const auto& params = u.params();

            bool sleep = params.contains("sleep");

            std::ptrdiff_t offset = -1;
            if (auto state = params.find("state"); state != params.end()) {
                EMU_UNWRAP_OR_LOG(emu::from_chars((*state).value, offset),
                    "Failed to parse state parameter in url '{}'", u);
            }
            return Waiter(&barrier.get(), WaiterConfig{sleep, offset});
        });
    }

    // void tag_invoke( const value_from_tag&, json::value& json, const Waiter& w) {
    //     auto barrier_url = sardine::url_of_or_throw(*w.barrier);

    //     auto& obj = json.emplace_object();

    //     obj = {
    //         {"url", barrier_url},
    //         {"sleep", w. sleep}
    //     };

    //     if (w.state != nullptr) {
    //         auto offset = w.state - w.barrier->locks.get();
    //         obj.emplace("offset", offset);
    //     }
    // }

    // result_for<Waiter, json::value>::type tag_invoke( const try_value_to_tag< Waiter >&, const json::value& json) {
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

    //     auto maybe_barrier = sardine::from_url<Barrier&>(*maybe_url);
    //     if (not maybe_barrier) {
    //         EMU_COLD_LOGGER("url '{}' does not represent a Barrier", *maybe_url);
    //         return maybe_barrier.error();
    //     }

    //     Barrier& barrier = *maybe_barrier;

    //     std::ptrdiff_t offset = -1;
    //     if (auto maybe_offset = json::try_at<std::ptrdiff_t>(obj, "offset"); maybe_offset) {
    //         offset = *maybe_offset;
    //     }

    //     return Waiter{&barrier, WaiterConfig{*maybe_sleep, offset}};

    // }

    // void tag_invoke( const value_from_tag&, json::value& json, const Notifier& n) {
    //     tag_invoke(value_from_tag{}, json, static_cast<const Waiter&>(n));
    // }

    // result_for<Notifier, json::value>::type tag_invoke( const try_value_to_tag< Notifier >&, const json::value& json) {
    //     auto res = try_value_to<Waiter>(json);
    //     if (res) {
    //         return Notifier{std::move(*res)};
    //     } else {
    //         return res.error();
    //     }
    // }

} // namespace sardine::sync
