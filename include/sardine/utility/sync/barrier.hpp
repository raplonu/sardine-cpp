#pragma once

#include <cstddef>
#include <sardine/utility/sync/spin_lock.hpp>
#include <sardine/utility/sync/barrier.hpp>

namespace sardine::sync
{

    // using lock_vector = region::managed::vector<lock_state>;

    // using unique_locks = region::managed::unique_ptr<lock_state[]>;
    // using lock_iterator = lock_vector::iterator;

    /**
     * @brief A simple config struct to create a waiter.
     *
     */
    struct WaiterConfig
    {
        /// If the waiter should sleep when waiting.
        bool sleep = false;
        /// The offset of the lock in the barrier.
        std::ptrdiff_t offset = -1;
    };

    /**
     * @brief A simple config struct to create a notifier.
     *
     */
    struct NotifierConfig : WaiterConfig
    {
        /// If the notifier should wait for the barrier to be released.
        bool and_wait = false;
    };


    /**
     * @brief A simple barrier implementation.
     *
     * This barrier is a simple implementation of a barrier that can be used to synchronize threads or processes.
     *
     */
    struct Barrier
    {
        region::managed::allocator<lock_state> alloc; size_t nb_waiters;
        region::managed::offset_ptr<lock_state> locks;
        boost::ipc_atomic<size_t> count, notifier_nb;
        boost::ipc_atomic<bool> sleeping_state = true;
        bool sleep = false;

        /**
         * @brief Construct a new Barrier object
         *
         * @param waiters list of waiters configuration
         * @param notifiers list of notifiers configuration
         * @param alloc the allocator to use
         */
        Barrier(std::span<WaiterConfig> waiters, std::span<NotifierConfig> notifiers, region::managed::allocator<lock_state> alloc)
            : alloc(alloc), nb_waiters(waiters.size())
            , count(notifiers.size()), notifier_nb(notifiers.size())
            , sleep(false)
        {
            for (const auto& n : notifiers)
                if(n.and_wait) nb_waiters++;

            locks = alloc.allocate(nb_waiters);
            for (size_t i = 0; i < nb_waiters; ++i)
                new (locks.get() + i) lock_state(LockState::Locked);

            size_t offset = 0;

            for (auto& w : waiters) {
                sleep |= w.sleep;

                w.offset = offset++;
            }

            for (auto& n : notifiers) {
                sleep |= n.sleep;

                if (n.and_wait) n.offset = offset++;
            }
        }

        /**
         * @brief Move construct a new Barrier object
         *
         * @param other the barrier to move
         */
        Barrier(Barrier&& other)
            : alloc(other.alloc), nb_waiters(other.nb_waiters)
            , locks(std::exchange(other.locks, nullptr)), count(other.count.load()), notifier_nb(other.notifier_nb.load())
            , sleeping_state(other.sleeping_state.load()), sleep(other.sleep)
        {}

        /**
         * @brief Destroy the Barrier object
         *
         */
        ~Barrier() {
            if (locks)
                alloc.deallocate(locks, nb_waiters);
        }

        /**
         * @brief Release the barrier.
         *
         * This function releases the barrier and wakes up all the waiters.
         *
         * @return true if the barrier was released, false otherwise
         */
        bool release() {
            if (count.sub(1, boost::memory_order_release) == 0) {
                // first, unlock all the locks
                release_all_locks();

                // If waiters are sleeping, wake them up
                if (sleep) {
                    auto new_value = not sleeping_state.load(boost::memory_order_acquire);
                    sleeping_state.store(new_value, boost::memory_order_release);

                    // syscall to wake up all the waiters
                    sleeping_state.notify_all();
                }

                count.store(notifier_nb.load(), boost::memory_order_release);

                return true;
            }

            return false;
        }

    private:
        void release_all_locks() {
            for (auto& lock : std::span(locks.get(), nb_waiters))
                lock.store(LockState::Unlocked, boost::memory_order_release);

        }
    };

    /**
     * @brief A simple waiter implementation.
     *
     * This waiter is a simple implementation of a waiter that can be used to synchronize threads or processes.
     *
     */
    struct Waiter
    {
        Barrier* barrier;

        lock_state* state = nullptr;
        bool sleep = false;

        /**
         * @brief Construct a new Waiter object
         *
         * @param barrier the barrier to wait on
         * @param state the state of the lock
         * @param sleep if the waiter should sleep
         */
        Waiter(Barrier* barrier, lock_state* state, bool sleep)
            : barrier(barrier)
            , state(state)
            , sleep(sleep)
        {}


        /**
         * @brief Construct a new Waiter object
         *
         * @param barrier the barrier to wait on
         * @param config the configuration of the waiter
         */
        Waiter(Barrier* barrier, const WaiterConfig& config)
            : Waiter(barrier, get_state(barrier, config), config.sleep)
        {}

        /**
         * @brief Try to acquire the lock.
         *
         * @return true if the lock was acquired
         * @return false if the lock was not acquired
         */
        bool try_acquire()
        {
            return state->exchange(LockState::Locked, boost::memory_order_acquire) != LockState::Locked;
        }

        /**
         * @brief Acquire the lock.
         *
         */
        void acquire()
        {
            if (not try_acquire()) {
                if (sleep)
                    sleep_acquire();
                else
                    spin_acquire();
            }

        }

    private:
        void spin_acquire()
        {
            while (not try_acquire()) {
                /* busy-wait */
            }
        }

        void sleep_acquire()
        {
            auto last_state = barrier->sleeping_state.load();
            // Still use a while loop to avoid spurious wakeups
            // and to reset the state if the thread is woken up
            while(not try_acquire()) {
                // Do not sleep on the waiter's own state.
                barrier->sleeping_state.wait(last_state);
            };
        }

    protected:
        static lock_state* get_state(Barrier* barrier, const WaiterConfig& config) {
            if (config.offset < 0 or config.offset >= barrier->nb_waiters)
                return nullptr;

            return barrier->locks.get() + config.offset;
        }

    public:
        result<url> url_of() const;

        static result<Waiter> from_url(const sardine::url_view& u);

    };


    struct Notifier : Waiter
    {

        Notifier(Waiter&& w)
            : Waiter(w.barrier, w.state, w.sleep)
        {}

        Notifier(Barrier* barrier, const NotifierConfig& config)
            : Waiter(barrier, config)
        {}

        bool release()
        {
            auto barrier_released = barrier->release();

            // A non null state means that the notifier is also a waiter
            if (state != nullptr) {
                if (not barrier_released) {
                    // If the barrier was not released, we wait for it to be released
                    acquire();
                } else {
                    // If the barrier was released, we reset the state
                    //TODO: check if we need to reset the state
                    state->store(LockState::Locked, boost::memory_order_release);
                }

            }

            return barrier_released;

        }

        using Waiter::url_of;

        static result<Notifier> from_url(const sardine::url_view& u) {
            return Waiter::from_url(u).map([](Waiter&& w) {
                return Notifier(std::move(w));
            });
        }

    };

    // void tag_invoke( const value_from_tag&, json::value& json, const Waiter& w);

    // result_for<Waiter, json::value>::type tag_invoke( const try_value_to_tag< Waiter >&, const json::value& json);

    // void tag_invoke( const value_from_tag&, json::value& json, const Notifier& n);

    // result_for<Notifier, json::value>::type tag_invoke( const try_value_to_tag< Notifier >&, const json::value& json);

} // namespace sardine::sync

template<typename Alloc>
struct std::uses_allocator<sardine::sync::Barrier, Alloc> : std::true_type {};
