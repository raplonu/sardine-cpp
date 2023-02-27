#pragma once

#include <boost/interprocess/sync/named_semaphore.hpp>
#include <boost/interprocess/sync/interprocess_semaphore.hpp>

namespace sardine
{

    using boost::interprocess::named_semaphore;
    using boost::interprocess::interprocess_semaphore;

} // namespace sardine
