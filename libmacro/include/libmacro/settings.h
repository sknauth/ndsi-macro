// SPDX-FileCopyrightText: 2026 Steffen Knauth
// SPDX-License-Identifier: MIT

#ifndef LIBMACRO_SETTINGS_H
#define LIBMACRO_SETTINGS_H

namespace libmacro {

struct Preferences {
    bool macroMode;
    bool confirmQuit;
};

// Call after mounting FAT and before changing the media directory. On DS this
// pins the startup volume for the settings editor as well as startup reads.
Preferences LoadPreferences();

enum class MacroOverride { Inherit, Off, On };
struct GlobalSettings {
    MacroOverride macroMode = MacroOverride::Inherit;
    bool confirmQuit = false;
};

enum class SettingsResult { Ok, Unsupported, StorageError };
SettingsResult ReadGlobalSettings(GlobalSettings &settings);
SettingsResult SaveGlobalSettings(GlobalSettings settings);

}

#endif
