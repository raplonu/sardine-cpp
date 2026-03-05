#pragma once

#include <sardine/config.hpp>

#include <boost/interprocess/sync/interprocess_semaphore.hpp>
#include <sardine/utility/sync/barrier.hpp>

namespace sardine::sync
{

    /**
     * @brief A simple semaphore implementation.
     *
     */
    using semaphore_t = boost::interprocess::interprocess_semaphore;

    /**
     * @brief A simple mutex implementation.
     *
     */
    using mutex_t = boost::interprocess::interprocess_mutex;

    /**
     * @brief A simple scoped lock implementation.
     *
     */
    using scoped_lock = boost::interprocess::scoped_lock<mutex_t>;

} // namespace sardine::sync
