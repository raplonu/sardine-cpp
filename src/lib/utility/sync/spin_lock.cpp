#include <sardine/utility/sync/spin_lock.hpp>
#include <sardine/type/json.hpp>

namespace sardine::sync
{

    json::array SpinLock::make_manifest(const memory::issuer& issuer, bool sleep) {
        return {issuer.make_manifest(make_mapping_descriptor<lock_state>()), json::bj::value_from(sleep)};
    }

    SpinLock SpinLock::from_manifest(memory::request<lock_state&> req, bool sleep) {

        return SpinLock{&req.value.get(), sleep};
    }

} // namespace sardine::sync
