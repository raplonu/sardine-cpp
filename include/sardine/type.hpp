#pragma once

#include <sardine/config.hpp>
#include <sardine/logger.hpp>
#include <sardine/error.hpp>

#include <emu/capsule.hpp>
#include <emu/type_traits.hpp>
#include <emu/expected.hpp>
#include <emu/optional.hpp>
#include <emu/cstring_view.hpp>
#include <emu/span.hpp>
#include <emu/container.hpp>

#include <boost/uuid/uuid.hpp>

#include <cstddef>
#include <string>
#include <string_view>
#include <list>
#include <initializer_list>

namespace sardine
{
    inline constexpr auto scheme_key = "scheme";
    inline constexpr auto mapping_key = "mapping";
    inline constexpr auto data_key = "data";

    using std::size_t, std::byte, std::string, std::string_view, std::dynamic_extent;

    using emu::span, emu::container, emu::cstring_view, emu::capsule;

    using emu::optional, emu::nullopt, emu::in_place, emu::unexpected;

    using span_b = std::span<byte>;
    using span_cb = std::span<const byte>;

    using container_b = emu::container<byte>;
    using container_cb = emu::container<const byte>;

    using boost::uuids::uuid;

    struct bag
    {
        std::list<capsule> items;

        bag() = default;

        bag(std::initializer_list<capsule> init) : items(init) {}

        // Guarded so a single bag argument can never select this over the copy/move
        // constructors (an unconstrained forwarding ctor would hijack bag(non_const_bag)).
        template<typename... Args>
            requires (sizeof...(Args) >= 1)
                  && (sizeof...(Args) != 1 || (... && (not std::is_same_v<emu::rm_cvref<Args>, bag>)))
        bag(Args&&... args) : items{capsule(EMU_FWD(args))...} {}

        bag(const bag&) = default;
        bag(bag&&) = default;

        bag& operator=(const bag&) = default;
        bag& operator=(bag&&) = default;

        ~bag() = default;

        void add(capsule cap) {
            items.push_back(std::move(cap));
        }
    };

} // namespace sardine
