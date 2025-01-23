#pragma once

#include <sardine/type/json.hpp>
#include <sardine/config.hpp>
#include <sardine/type/url.hpp>
#include <sardine/region/managed.hpp>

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
            try_lock();
            while(state->wait(LockState::Locked) == LockState::Locked) {
                /* sleep */
            };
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
         * @brief Get the url of the lock.
         *
         * @return result<url> the url of the lock
         */
        result<url> url_of() const;

        /**
         * @brief Create a new SpinLock object from a url.
         *
         * @param u the url of the lock
         * @return result<SpinLock> the new SpinLock object
         */
        static result<SpinLock> from_url(const sardine::url_view& u);
    };

    // void tag_invoke( const value_from_tag&, json::value& json, const SpinLock& sl);

    // result_for<SpinLock, json::value>::type tag_invoke( const try_value_to_tag< SpinLock >&, const json::value& json);

} // namespace sardine::sync
