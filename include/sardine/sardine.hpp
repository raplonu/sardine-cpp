#pragma once

#include <sardine/manifest/mapper.hpp>

namespace sardine
{

    template<typename T, typename... Args>
    auto make_manifest(Args&&... args) {
        return spe::manifest_mapper<T>().make_manifest(EMU_FWD(args)...);
    }

} // namespace sardine
