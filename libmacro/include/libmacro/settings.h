// SPDX-FileCopyrightText: 2026 Steffen Knauth
// SPDX-License-Identifier: MIT

#ifndef LIBMACRO_SETTINGS_H
#define LIBMACRO_SETTINGS_H

namespace libmacro {

struct Preferences {
    bool macroMode;
    bool confirmQuit;
};

// Reads the optional global and TWiLight files on the caller's active volume.
Preferences LoadPreferences();

}

#endif
