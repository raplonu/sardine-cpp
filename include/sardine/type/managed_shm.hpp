#pragma once

#include <boost/interprocess/managed_shared_memory.hpp>
#include <boost/interprocess/containers/vector.hpp>
#include <boost/interprocess/containers/string.hpp>

namespace sardine
{
    using boost::interprocess::managed_shared_memory;

    using segment_manager = boost::interprocess::managed_shared_memory::segment_manager;

    using shm_allocator = boost::interprocess::allocator<char, segment_manager>;

} // namespace sardine
