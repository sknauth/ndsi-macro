// SPDX-FileCopyrightText: 2026 Steffen Knauth
// SPDX-License-Identifier: MIT

#ifndef LIBMACRO_HOTKEYS_H
#define LIBMACRO_HOTKEYS_H

#include <cstdint>

namespace libmacro::key {

// Nintendo DS key snapshot layout, shared by the target SDKs and host tests.
constexpr std::uint32_t A = 1u << 0;
constexpr std::uint32_t B = 1u << 1;
constexpr std::uint32_t Select = 1u << 2;
constexpr std::uint32_t Start = 1u << 3;
constexpr std::uint32_t Up = 1u << 6;
constexpr std::uint32_t Down = 1u << 7;
constexpr std::uint32_t R = 1u << 8;
constexpr std::uint32_t L = 1u << 9;
constexpr std::uint32_t X = 1u << 10;
constexpr std::uint32_t Touch = 1u << 12;
constexpr std::uint32_t Lid = 1u << 13;

constexpr std::uint32_t Display = L | Start;
constexpr std::uint32_t Quit = L | R | Down | B;
constexpr std::uint32_t QuickMenu = L | R | Select;

constexpr bool QuickMenuPressed(std::uint32_t held, std::uint32_t pressed)
{
    // Let native SELECT work when pressed first. Press SELECT with both
    // shoulders held (or press all three together) to reserve the chord.
    return (held & ~Touch) == QuickMenu && (pressed & Select);
}

}

#endif
