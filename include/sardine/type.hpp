#pragma once

#include <emu/expected.hpp>

#include <boost/core/demangle.hpp>
#include <boost/interprocess/creation_tags.hpp>

#include <fmt/format.h>

#include <cstddef>
#include <span>
#include <variant>

namespace sardine
{

    using span_b = std::span<std::byte>;
    using span_cb = std::span<const std::byte>;

    template<typename T>
    using result = emu::expected<T, std::string>;

    // template<typename T>
    // using intermediate_result = std::variant<std::monostate, result<T>>;

    template<typename Data>
    struct UpdatableData
    {
        Data data;
        bool updated = false;
    };

    using boost::interprocess::create_only_t;
    using boost::interprocess::open_only_t;
    using boost::interprocess::open_read_only_t;
    using boost::interprocess::open_or_create_t;
    using boost::interprocess::open_copy_on_write_t;

    using boost::interprocess::create_only;
    using boost::interprocess::open_only;
    using boost::interprocess::open_read_only;
    using boost::interprocess::open_or_create;
    using boost::interprocess::open_copy_on_write;

    struct heap_allocator_tag {};

    constexpr heap_allocator_tag heap_allocator;

} // namespace sardine
