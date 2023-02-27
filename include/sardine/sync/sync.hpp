#pragma once

namespace sardine::sync
{

    struct Ctx
    {

    };

    struct Waitable
    {

        virtual void wait(Ctx ctx) const = 0;
        virtual bool try_wait(Ctx ctx) const = 0;
    };

    struct Notifier
    {

        virtual void notify(Ctx ctx) const = 0;
    };

    struct Interface
    {
        virtual Waitable waiter(Ctx ctx) const = 0;
        virtual Notifier notifier(Ctx ctx) const = 0;
    };


    struct Semaphore : Interface, Waitable, Notifier
    {
        boost::interprocess::named_semaphore sem;

        Semaphore(std::string name, unsigned int initial_value)
            : sem{boost::interprocess::open_or_create, name.c_str(), initial_value}
        {
        }

        void wait(Ctx ctx) const {
            sem.wait();
        }

        bool try_wait(Ctx ctx) const {
            return sem.try_wait();
        }

        void notify(Ctx ctx) const {
            sem.post();
        }

        Waitable waiter(Ctx ctx) const {
            return *this;
        }

        Notifier notifier(Ctx ctx) const {
            return *this;
        }
    };

} // namespace sardine::sync


// Sync is a combination of "or" and "and" locks.
// Case A or B. If A unlock and the computation continue. After, if B. I won't unlock again.
// There is a notion of iteration number. A lock and unlock is only relevant for a given iteration..
// composition of locks is a lock.