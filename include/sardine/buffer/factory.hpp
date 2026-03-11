#pragma once

#include <sardine/type.hpp>
#include <sardine/type/json.hpp>
#include <sardine/mapping_descriptor/interface.hpp>

namespace sardine::buffer
{

    struct factory
    {
        virtual ~factory() = default;

        virtual json::object make_data_manifest(const sardine::interface::mapping_descriptor& mapping) const = 0;

        virtual string_view scheme() const = 0;

        virtual json::object make_manifest(const sardine::interface::mapping_descriptor& mapping) const;
    };

} // namespace sardine::buffer
