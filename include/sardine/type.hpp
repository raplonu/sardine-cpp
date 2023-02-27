#pragma once

#include <boost/interprocess/managed_shared_memory.hpp>
#include <boost/interprocess/shared_memory_object.hpp>
#include <boost/interprocess/containers/vector.hpp>
#include <boost/interprocess/containers/string.hpp>
#include <boost/core/demangle.hpp>

#include <jsoncons/json.hpp>
#include <jsoncons/pretty_print.hpp>

#include <fmt/format.h>
#include <fmt/ostream.h>

namespace sardine
{

    template<typename Data>
    struct UpdatableData
    {
        Data data;
        bool updated = false;
    };

    template <typename T>
    struct type_name
    {
    };

    template <typename T>
    constexpr type_name<T> type_name_v;

} // namespace sardine

template <typename T>
struct fmt::formatter<sardine::UpdatableData<T>>
{
    constexpr auto parse(format_parse_context& ctx) {
        return ctx.begin();
    }

    template <typename FormatContext>
    auto format(sardine::UpdatableData<T> const &data, FormatContext &ctx) const
    {
        return fmt::format_to(ctx.out(), "{{data: {}, updated: {}}}", data.data, data.updated);
    }
};

template <typename T>
struct fmt::formatter<sardine::type_name<T>> : fmt::formatter<std::string>
{
    template <typename FormatContext>
    auto format(sardine::type_name<T>, FormatContext &ctx) const
    {
        return fmt::formatter<std::string>::format(boost::core::demangle(typeid(T).name()), ctx);
    }
};
