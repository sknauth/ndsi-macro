// SPDX-FileCopyrightText: 2026 Steffen Knauth
// SPDX-License-Identifier: MIT

#ifndef LIBMACRO_MENU_H
#define LIBMACRO_MENU_H

#include <cstdint>
#include <libmacro/settings.h>

namespace libmacro {

// GlobalSettings is handled within RunQuickMenu when the adapter enables it.
enum class Action { Resume, SaveState, LoadState, Reset, GlobalSettings, EmulatorMenu, Quit };

constexpr unsigned ActionBit(Action action) { return 1u << static_cast<unsigned>(action); }

struct MenuActions {
    unsigned supported;
    unsigned available;
};

constexpr int PanelWidth = 192;
constexpr int PanelHeight = 128;

// A synchronous foreground session. The adapter owns screen resources and pause.
struct MenuUi {
    std::uint32_t (*held)();
    void (*waitFrame)();
    // Row-major 4bpp indices; see panel::Color and ActivePanelPalette().
    void (*present)(const std::uint8_t *pixels);
    // Optional adapter boundary for platforms with a constrained foreground stack.
    SettingsResult (*saveSettings)(GlobalSettings) = SaveGlobalSettings;
};

// Opens the primary page with the requested primary action focused, if supported.
Action RunQuickMenu(const MenuUi &ui, MenuActions actions, Action initial);
// True only when A confirms. In an informational dialog either button dismisses.
bool RunDialog(const MenuUi &ui, const char *title, const char *detail, bool confirmation,
               const char *confirmControls = "A: QUIT     B: CANCEL");

}

#endif
