#pragma once
// If the user wants to change the logger,
// they can define `EMU_LOGGER` here before the first include.

#include <fmt/color.h>

#ifndef EMU_LOGGER

#define EMU_LOGGER(COLOR, ...)                                    \
    ::fmt::print(stderr, ::fmt::fg(COLOR), "{}:{}: ", __FILE__, __LINE__); \
    ::fmt::print(stderr, ::fmt::fg(COLOR), __VA_ARGS__);          \
    ::fmt::print(stderr, "\n")

#endif // EMU_LOGGER

#include <emu/macro.hpp>
