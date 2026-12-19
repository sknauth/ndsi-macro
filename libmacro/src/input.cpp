// SPDX-FileCopyrightText: 2026 Steffen Knauth
// SPDX-License-Identifier: MIT

#include <libmacro/input.h>

namespace libmacro {

DisplayInput DisplayShortcut::Filter(std::uint32_t held, std::uint32_t pressed)
{
    blocked &= held;
    auto keys = held & ~blocked;
    const bool toggle = (held & ~touch) == chord && (pressed & keys & start);

    // Reserve START until it is released, even if the shoulder is released first
    // or other held buttons prevent the display switch.
    if ((held & chord) == chord) {
        blocked |= start;
        keys &= ~start;
    }
    if (toggle) {
        blocked |= held & touch;
        keys = 0;
    }
    return {keys, toggle};
}

}
