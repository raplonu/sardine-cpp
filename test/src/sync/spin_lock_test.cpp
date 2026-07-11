#include <gtest/gtest.h>

#include <sardine/sardine.hpp>
#include <sardine/utility/sync/spin_lock.hpp>
#include <sardine/memory.hpp>
#include <sardine/region/host.hpp>

#include <config.hpp>

#include <atomic>
#include <chrono>
#include <thread>

using namespace sardine;
using sync::SpinLock;
using sync::LockState;
using sync::lock_state;
namespace host = sardine::region::host;

namespace
{

    TEST(SpinLock, InitialStateReflectsBacking)
    {
        lock_state state{LockState::Unlocked};
        const SpinLock sl{&state, /*sleep=*/false};

        EXPECT_EQ(sl.value(), LockState::Unlocked);
        EXPECT_FALSE(sl.is_locked());
    }

    TEST(SpinLock, TryLockSucceedsThenFails)
    {
        lock_state state{LockState::Unlocked};
        SpinLock sl{&state, /*sleep=*/false};

        EXPECT_TRUE(sl.try_lock());
        EXPECT_TRUE(sl.is_locked());

        // Already held: second attempt must fail and leave the lock held.
        EXPECT_FALSE(sl.try_lock());
        EXPECT_TRUE(sl.is_locked());
    }

    TEST(SpinLock, LockUnlockRoundTrip)
    {
        lock_state state{LockState::Unlocked};
        SpinLock sl{&state, /*sleep=*/false};

        sl.lock();
        EXPECT_EQ(sl.value(), LockState::Locked);

        sl.unlock();
        EXPECT_EQ(sl.value(), LockState::Unlocked);

        // Lock is reusable after unlock.
        EXPECT_TRUE(sl.try_lock());
    }

    TEST(SpinLock, SpinModeContendedAcquire)
    {
        lock_state state{LockState::Unlocked};
        SpinLock sl{&state, /*sleep=*/false};

        sl.lock();

        std::atomic<bool> acquired{false};
        std::thread t([&] {
            sl.lock();        // must block until the main thread unlocks
            acquired.store(true);
            sl.unlock();
        });

        // Give the thread time to reach the busy-wait; it must not acquire yet.
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        EXPECT_FALSE(acquired.load());

        sl.unlock();
        t.join();

        EXPECT_TRUE(acquired.load());
        EXPECT_FALSE(sl.is_locked());
    }

    // Exercises the fixed sleep_lock: a sleeping waiter must block while the lock is
    // held, wake on notify, and then hold the lock exclusively (no lost mutual
    // exclusion, no uncontended deadlock).
    TEST(SpinLock, SleepModeContendedAcquire)
    {
        lock_state state{LockState::Unlocked};
        SpinLock sl{&state, /*sleep=*/true};

        sl.lock();

        std::atomic<bool> acquired{false};
        std::thread t([&] {
            sl.lock();        // sleeps until notified by unlock
            acquired.store(true);
            sl.unlock();
        });

        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        EXPECT_FALSE(acquired.load());

        sl.unlock();          // wakes the sleeping waiter
        t.join();

        EXPECT_TRUE(acquired.load());
        EXPECT_FALSE(sl.is_locked());
    }

    // Uncontended sleep-mode lock must not deadlock: try_lock-first means we never
    // sleep on an already-free lock.
    TEST(SpinLock, SleepModeUncontendedDoesNotBlock)
    {
        lock_state state{LockState::Unlocked};
        SpinLock sl{&state, /*sleep=*/true};

        sl.lock();
        EXPECT_TRUE(sl.is_locked());
        sl.unlock();
        EXPECT_FALSE(sl.is_locked());
    }

    // =====================================================================
    // make_manifest / from_manifest
    // =====================================================================

    TEST(SpinLockManifest, SpinModeRoundTrip)
    {
        constexpr auto shm_name = "SpinLock.SpinModeRoundTrip";
        auto _ = sardine_test::shm_remover(shm_name);

        auto manifest = sardine::make_manifest<SpinLock>(host::shm_issuer{shm_name}, /*sleep = */ false);

        auto ctx = sardine::context{};
        auto r   = ctx.from_manifest<SpinLock>(manifest);
        ASSERT_TRUE(r) << fmt::to_string(emu::pretty(r.error()));

        SpinLock sl = r.value();
        EXPECT_FALSE(sl.sleep);

        // POSIX shm is zero-initialized; Locked == 0, so normalize before use.
        sl.unlock();
        EXPECT_FALSE(sl.is_locked());

        sl.lock();
        EXPECT_TRUE(sl.is_locked());
        sl.unlock();
        EXPECT_FALSE(sl.is_locked());
    }

    TEST(SpinLockManifest, SleepModeRoundTrip)
    {
        constexpr auto shm_name = "SpinLock.SleepModeRoundTrip";
        auto _ = sardine_test::shm_remover(shm_name);

        auto manifest = SpinLock::make_manifest(host::shm_issuer{shm_name}, /*sleep=*/true);

        auto ctx = sardine::context{};
        auto r   = ctx.from_manifest<SpinLock>(manifest);
        ASSERT_TRUE(r) << fmt::to_string(emu::pretty(r.error()));

        SpinLock sl = r.value();
        EXPECT_TRUE(sl.sleep);

        // Normalize zero-init shm state before use.
        sl.unlock();
        EXPECT_FALSE(sl.is_locked());

        sl.lock();
        EXPECT_TRUE(sl.is_locked());
        sl.unlock();
        EXPECT_FALSE(sl.is_locked());
    }

    // Two SpinLocks from the same manifest must alias the same backing lock_state:
    // locking through one must be visible through the other.
    TEST(SpinLockManifest, TwoViewsShareBacking)
    {
        constexpr auto shm_name = "SpinLock.TwoViewsShareBacking";
        auto _ = sardine_test::shm_remover(shm_name);

        auto manifest = SpinLock::make_manifest(host::shm_issuer{shm_name}, /*sleep=*/false);

        auto ctx = sardine::context{};
        auto r1  = ctx.from_manifest<SpinLock>(manifest);
        auto r2  = ctx.from_manifest<SpinLock>(manifest);
        ASSERT_TRUE(r1) << fmt::to_string(emu::pretty(r1.error()));
        ASSERT_TRUE(r2) << fmt::to_string(emu::pretty(r2.error()));

        SpinLock sl1 = r1.value();
        const SpinLock sl2 = r2.value();

        EXPECT_EQ(sl1.state, sl2.state);

        // Normalize zero-init shm state; both views alias the same backing.
        sl1.unlock();
        EXPECT_FALSE(sl2.is_locked());

        sl1.lock();
        EXPECT_TRUE(sl2.is_locked());

        sl1.unlock();
        EXPECT_FALSE(sl2.is_locked());
    }

} // namespace
