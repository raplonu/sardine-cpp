#include <sardine/utility.hpp>

#include <boost/uuid/random_generator.hpp>

namespace sardine
{

    uuid generate_uuid() {
        boost::uuids::random_generator gen;
        return gen();
    }

} // namespace sardine