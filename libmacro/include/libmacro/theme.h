// SPDX-FileCopyrightText: 2026 Steffen Knauth
// SPDX-License-Identifier: MIT

#ifndef LIBMACRO_THEME_H
#define LIBMACRO_THEME_H

#include <array>
#include <cstdint>

namespace libmacro {

enum class Theme : std::uint8_t { Blue, WineRed, DarkBrown, Yellow, Green, HighContrast, Count };

constexpr Theme NextTheme(Theme theme)
{
    return static_cast<Theme>((static_cast<unsigned>(theme) + 1) % static_cast<unsigned>(Theme::Count));
}

const char *ThemeLabel(Theme theme);

namespace panel {
// 4bpp sprite indices. Zero is transparent regardless of its palette value.
enum Color : std::uint8_t { Transparent, Background, Ink, Selection, Muted, Border, SelectedInk, SelectedMuted, ColorCount };
}

using PanelPalette = std::array<std::uint16_t, panel::ColorCount>;

// RGB555, as loaded at startup by LoadPreferences. Adapters own the hardware
// palette and restore its previous contents when releasing their overlay.
const PanelPalette &ActivePanelPalette();

}

#endif
