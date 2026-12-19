// SPDX-FileCopyrightText: 2026 Steffen Knauth
// SPDX-License-Identifier: MIT

#ifndef LIBMACRO_INPUT_H
#define LIBMACRO_INPUT_H

#include <cstdint>
#include <libmacro/hotkeys.h>

namespace libmacro {

struct DisplayInput {
    std::uint32_t keys;
    bool toggleView;
};

class DisplayShortcut {
public:
    constexpr DisplayShortcut() : chord(key::Display), start(key::Start), touch(key::Touch) {}
    constexpr DisplayShortcut(std::uint32_t shoulder, std::uint32_t start, std::uint32_t touch)
        : chord(shoulder | start), start(start), touch(touch) {}

    void BlockUntilReleased(std::uint32_t held) { blocked |= held; }
    DisplayInput Filter(std::uint32_t held, std::uint32_t pressed);

private:
    std::uint32_t chord;
    std::uint32_t start;
    std::uint32_t touch;
    std::uint32_t blocked = 0;
};

}

#endif
