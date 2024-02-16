#pragma once

namespace sardine::shared_memory
{

    using impl_t = boost::interprocess::shared_memory_object;

    using mapped_region = boost::interprocess::mapped_region;

} // namespace sardine::shared_memory
/home/jbernard/workspace/next/sardine/include/sardine/object