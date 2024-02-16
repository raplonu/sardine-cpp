#include<sardine/context.hpp>

namespace sardine
{

    host_ctx& default_ctx() {
        static host_ctx ctx;
        return ctx;
    }

} // namespace sardine
