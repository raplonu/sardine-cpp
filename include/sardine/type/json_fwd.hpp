#pragma once

#include <sardine/config.hpp>

#include <boost/json/fwd.hpp>
#include <boost/system/result.hpp>

namespace sardine::json
{

    using boost::system::result;

    namespace bj = boost::json;

    using bj::value;
    using bj::object;
    using bj::array;
    using bj::string;

    using bj::value_from_tag;
    using bj::try_value_to_tag;
    using bj::value_to_tag;

    using bj::value_to;
    // using bj::try_value_to;

} // namespace sardine::json
