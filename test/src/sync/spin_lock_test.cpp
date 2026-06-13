#include <gtest/gtest.h>

#include <sardine/utility/sync/spin_lock.hpp>

#include <atomic>
#include <chrono>
#include <thread>

using namespace sardine;
using sync::SpinLock;
using sync::LockState;
using sync::lock_state;

namespace
{

    TEST(SpinLock, InitialStateReflectsBacking)
    {
        lock_state state{LockState::Unlocked};
        SpinLock sl{&state, /*sleep=*/false};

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

} // namespace
