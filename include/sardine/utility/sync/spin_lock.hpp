#pragma once

#include <sardine/type.hpp>
#include <sardine/type/json.hpp>
#include <sardine/memory.hpp>

#include <boost/atomic/ipc_atomic.hpp>

namespace sardine::sync
{
    enum class LockState {Locked, Unlocked};

    using lock_state = boost::ipc_atomic<LockState>;

    /**
     * @brief A simple spin lock implementation.
     *
     */
    struct SpinLock
    {

        // using type_mapper = type_mapper<lock_state>;

        /// The state of the lock.
        lock_state* state = nullptr;
        /// If the lock should sleep when waiting.
        bool sleep = false;

        /**
         * @brief Construct a new SpinLock object
         *
         * @param state the state of the lock
         * @param sleep if the lock should sleep
         */
        SpinLock(lock_state* state, bool sleep)
            : state(state)
            , sleep(sleep)
        {}

        /**
         * @brief Get the value of the lock.
         *
         * @return LockState the value of the lock
         */
        LockState value() const {
            return state->load();
        }

        /**
         * @brief Lock the lock.
         *
         */
        void lock()
        {
            if (sleep)
                sleep_lock();
            else
                spin_lock();

        }

        /**
         * @brief Try to lock the lock.
         *
         * @return true if the lock was acquired
         * @return false if the lock was not acquired
         */
        void spin_lock()
        {
            while (state->exchange(LockState::Locked, boost::memory_order_acquire) == LockState::Locked) {
                /* busy-wait */
            }
        }

        /**
         * @brief Lock the lock and sleep until it is unlocked.
         *
         */
        void sleep_lock()
        {
            // Loop on a real acquire: only sleep while the lock is actually held, and
            // re-attempt after every wake-up (including spurious ones). We return only
            // once *this* thread performed the Unlocked->Locked exchange, so on exit the
            // lock is held and mutual exclusion is preserved.
            while (not try_lock()) {
                state->wait(LockState::Locked);
            }
        }

        /**
         * @brief Try to lock the lock.
         *
         * @return true if the lock was acquired
         * @return false if the lock was not acquired
         */
        bool try_lock()
        {
            return state->exchange(LockState::Locked, boost::memory_order_acquire) != LockState::Locked;
        }

        /**
         * @brief Unlock the lock.
         *
         */
        void unlock()
        {
            state->store(LockState::Unlocked, boost::memory_order_release);
            if (sleep)
                state->notify_one();
        }

        /**
         * @brief Check if the lock is locked.
         *
         * @return true if the lock is locked
         * @return false if the lock is unlocked
         */
        bool is_locked() const
        {
            return state->load(boost::memory_order_acquire) == LockState::Locked;
        }

        /**
         * @brief Make a manifest for a SpinLock.
         *
         * @param issuer the issuer to use for the manifest
         * @param sleep if the lock should sleep
         * @return json::array the manifest for the SpinLock
         */
        static json::array make_manifest(const memory::issuer& issuer, bool sleep);

        /**
         * @brief Create a SpinLock from a manifest.
         *
         * @param request the request for the SpinLock
         * @param sleep if the lock should sleep
         * @return SpinLock
         */
        static SpinLock from_manifest(memory::request<lock_state&> request, bool sleep);
    };

} // namespace sardine::sync
