#pragma once

#include <unordered_map>
#include <string>

namespace sardine::system
{

    template<typename Node>
    using NodeMap = std::unordered_map<std::string, Node>;

} // namespace sardine::system
