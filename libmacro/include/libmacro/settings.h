// SPDX-FileCopyrightText: 2026 Steffen Knauth
// SPDX-License-Identifier: MIT

#ifndef LIBMACRO_SETTINGS_H
#define LIBMACRO_SETTINGS_H

#include <libmacro/theme.h>

namespace libmacro {

struct Preferences {
    bool macroMode;
    bool confirmQuit;
};

// Call after mounting FAT and before changing the media directory. On DS this
// pins the startup volume for reads and edits. Applies the startup panel theme.
Preferences LoadPreferences();

enum class MacroOverride { Inherit, Off, On };
struct GlobalSettings {
    MacroOverride macroMode = MacroOverride::Inherit;
    bool confirmQuit = false;
    Theme theme = Theme::Blue;
};

enum class SettingsResult { Ok, Unsupported, StorageError };
SettingsResult ReadGlobalSettings(GlobalSettings &settings);
SettingsResult SaveGlobalSettings(GlobalSettings settings);

}

#endif
