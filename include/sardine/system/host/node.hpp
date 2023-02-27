#pragma once

#include <sardine/system/host/node.hpp>
#include <sardine/system/host/context.hpp>

namespace sardine::host
{

    using Node = std::function<void(Context)>;

    using NodeMap = system::NodeMap<Node>;

} // namespace sardine::host
