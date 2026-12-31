#!/usr/bin/env python3
"""Exercise the production StellaDS frontend with the DS SDK boundary stubbed."""

import argparse
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stellads", type=Path, help="StellaDS checkout")
    parser.add_argument("--libmacro", type=Path, required=True, help="paired libmacro source directory")
    args = parser.parse_args()
    tests = Path(__file__).resolve().parent
    source = args.stellads.resolve() / "arm9" / "source"
    library = args.libmacro.resolve()
    with TemporaryDirectory(prefix="stellads-m3d1a-host-") as temp:
        # Exercise the native screenshot-key counter without touching video or storage.
        native = (source / "StellaDS.cpp").read_text(encoding="utf-8")
        start = native.index("static u16 ss_dampen = 0;")
        end = native.index("if (keys_pressed != last_keys_pressed)", start)
        (Path(temp) / "native-screenshot.inc").write_text(native[start:end], encoding="utf-8")
        executable = Path(temp) / "frontend"
        menu_flags = []
        if "X:OPTIONS" in (library / "src/menu.cpp").read_text():
            menu_flags.append("-DTEST_OPTIONS_PAGE")
        adapter = (source / "MacroFrontend.cpp").read_text()
        if "Action::GlobalSettings" in adapter:
            menu_flags.append("-DTEST_GLOBAL_SETTINGS")
        if "ActivePanelPalette" in adapter:
            menu_flags.append("-DTEST_THEME_ADAPTER")
        shortcut_bypass = "QuitOrigin::HeldShortcut" in adapter
        if shortcut_bypass:
            menu_flags.append("-DTEST_SHORTCUT_BYPASS")
        snapshot_result = "bool SaveState();" in (source / "savestate.h").read_text()
        if snapshot_result:
            menu_flags.append("-DTEST_SNAPSHOT_RESULT")
        subprocess.run([
            os.environ.get("CXX", "c++"), "-std=c++17", "-Wall", "-Wextra", "-Werror",
            *menu_flags, "-I", tests, "-I", source, "-I", temp, "-I", library / "include",
            tests / "frontend.cpp", library / "src" / "menu.cpp", library / "src" / "settings.cpp",
            library / "src" / "quit_policy.cpp",
            "-Wl,--wrap=fopen", "-o", executable,
        ], check=True)
        cases = ("routing", "swap-touch", "buffered-presentations", "macro-resume", "macro-game-resume",
                     "dual-back-muted", "dual-swapped-resume", "bank-conflict", "native-quit-off",
                     "native-quit-cancel", "savekey-busy-retry", "quick-menu-quit", "quit-hold",
                     "startup-quit-hold", "submenu-hold", "native-save", "native-load", "missing-save",
                     "busy-save", "reset-confirm", "reset-cancel", "native-panel", "reset-audio-input",
                     "panel-audio-input", "panel-muted-input", "snapshot-chord")
        if shortcut_bypass:
            cases += ("shortcut-savekey-busy",)
        if snapshot_result:
            cases += ("snapshot-save-result-error", "snapshot-load-result-error")
        for case in cases:
            subprocess.run([executable, case], check=True)
        path_test = Path(temp) / "snapshot-path"
        subprocess.run([
            os.environ.get("CXX", "c++"), "-std=c++17", "-Wall", "-Wextra", "-Werror", "-I", source,
            tests / "snapshot-path.cpp", source / "SaveStatePath.cpp", "-o", path_test,
        ], check=True)
        subprocess.run([path_test], cwd=temp, check=True)


if __name__ == "__main__":
    main()
