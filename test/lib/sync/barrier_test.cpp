#include <gtest/gtest.h>

#include <sardine/sardine.hpp>
#include <sardine/utility/sync/barrier.hpp>
#include <sardine/region/cache.hpp>

using namespace sardine;

// Barrier is maker-only (no from_manifest — its manifest is consumed by
// Waiter/Notifier via managed_request_emplace). Waiter/Notifier are the
// mirror image: reader-only.
static_assert(    cpts::has_make_manifest<sync::Barrier>);
static_assert(not cpts::has_from_manifest<sync::Barrier>);
static_assert(not cpts::has_make_manifest<sync::Waiter>);
static_assert(    cpts::has_from_manifest<sync::Waiter>);
static_assert(not cpts::has_make_manifest<sync::Notifier>);
static_assert(    cpts::has_from_manifest<sync::Notifier>);

namespace
{

    TEST(Barrier, ReleaseAcquire)
    {
        const cache::cache_issuer issuer;

        const sync::WaiterConfig waiter_conf[] = {
            {.sleep = true}
        };

        const sync::NotifierConfig notifier_conf[] = {
            {{.sleep = true}, /* .and_wait = */ false}
        };

        auto barrier_manifest = sardine::make_manifest<sync::Barrier>(issuer, waiter_conf, notifier_conf);

        auto manifest_waiter = barrier_manifest; manifest_waiter.push_back(0);
        auto manifest_notifier = barrier_manifest; manifest_notifier.push_back(0);

        // The context owns the managed_t handles and must outlive the waiter/notifier.
        auto ctx = sardine::context{};

        sync::Waiter m_waiter = ctx.from_manifest_or_throw<sync::Waiter>(manifest_waiter);
        sync::Notifier m_notifier = ctx.from_manifest_or_throw<sync::Notifier>(manifest_notifier);


        EXPECT_EQ(m_waiter.barrier, m_notifier.barrier);

        EXPECT_FALSE(m_waiter.try_acquire());

        EXPECT_TRUE(m_notifier.release());

        EXPECT_TRUE(m_waiter.try_acquire());
    }

    TEST(Barrier, TwoReleaseOneAcquire)
    {
        const cache::cache_issuer issuer;

        const sync::WaiterConfig waiter_conf[] = {
            {.sleep = true}
        };

        const sync::NotifierConfig notifier_conf[] = {
            {{.sleep = true}, /* .and_wait = */ false},
            {{.sleep = true}, /* .and_wait = */ false}
        };

        auto barrier_manifest = sardine::make_manifest<sync::Barrier>(issuer, waiter_conf, notifier_conf);

        auto manifest_waiter = barrier_manifest; manifest_waiter.push_back(0);

        auto manifest_notifier_0 = barrier_manifest; manifest_notifier_0.push_back(0);
        auto manifest_notifier_1 = barrier_manifest; manifest_notifier_1.push_back(1);

        // The context owns the managed_t handles and must outlive the waiter/notifiers.
        auto ctx = sardine::context{};

        sync::Waiter m_waiter = ctx.from_manifest_or_throw<sync::Waiter>(manifest_waiter);

        sync::Notifier m_notifier_0 = ctx.from_manifest_or_throw<sync::Notifier>(manifest_notifier_0);
        sync::Notifier m_notifier_1 = ctx.from_manifest_or_throw<sync::Notifier>(manifest_notifier_1);


        EXPECT_EQ(m_waiter.barrier, m_notifier_0.barrier);

        EXPECT_FALSE(m_waiter.try_acquire());

        EXPECT_FALSE(m_notifier_0.release()); // First release should not release the barrier

        EXPECT_FALSE(m_waiter.try_acquire()); // The waiter should still be blocked

        EXPECT_TRUE(m_notifier_1.release()); // Second release should release the barrier

        EXPECT_TRUE(m_waiter.try_acquire());
    }

} // namespace
