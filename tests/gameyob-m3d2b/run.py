#!/usr/bin/env python3
"""Run the production GameYob adapter and libmacro with DS boundaries stubbed."""

import argparse
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("gameyob", type=Path)
    parser.add_argument("--libmacro", type=Path, required=True)
    args = parser.parse_args()
    tests = Path(__file__).resolve().parent
    gameyob = args.gameyob.resolve()
    library = args.libmacro.resolve()
    with TemporaryDirectory(prefix="gameyob-m3d2b-host-") as temp:
        native = (gameyob / "arm9/source/inputhelper.cpp").read_text()
        adapter = (gameyob / "arm9/include/macrofrontend.h").read_text()
        adapter_source = (gameyob / "arm9/source/macrofrontend.cpp").read_text()
        native_actions = "void RunNativeMenu(" in adapter_source
        quit_enabled = "void SampleQuitShortcut();" in adapter
        snapshots_enabled = "bool saveState(int stateNum)" in native
        begin = native.index("int readKeysLastFrameCounter=0;")
        end = native.index("void forceReleaseKey(int key) {", begin)
        (Path(temp) / "native-input.inc").write_text(native[begin:end])
        display = (gameyob / "arm9/source/console.cpp").read_text()
        begin = display.index("void enableConsoleBacklight2()")
        end = display.index("void setupUnscaledScreens()", begin)
        (Path(temp) / "native-display.inc").write_text(display[begin:end])
        executable = Path(temp) / "frontend"
        quit_flags = ["-DTEST_QUIT", library / "src/quit_policy.cpp", "-Wl,--wrap=exit"] if quit_enabled else []
        snapshot_flags = ["-DTEST_SNAPSHOTS"] if snapshots_enabled else []
        native_flags = ["-DTEST_NATIVE_ACTIONS"] if native_actions else []
        if "X:OPTIONS" in (library / "src/menu.cpp").read_text():
            native_flags.append("-DTEST_OPTIONS_PAGE")
        if "ActivePanelPalette" in adapter_source:
            native_flags.append("-DTEST_THEME_ADAPTER")
        shortcut_bypass = "RequestShortcutQuit" in native
        if shortcut_bypass:
            native_flags.append("-DTEST_SHORTCUT_BYPASS")
        if "ShowSnapshotResult" in adapter_source:
            snapshot_flags.append("-DTEST_SNAPSHOT_RESULT")
        subprocess.run([
            os.environ.get("CXX", "c++"), "-std=c++20", "-Wall", "-Wextra", "-Werror",
            "-I", tests, "-I", gameyob / "arm9/source", "-I", gameyob / "arm9/include",
            "-I", gameyob / "include", "-I", temp, "-I", library / "include", tests / "frontend.cpp",
            library / "src/menu.cpp", library / "src/settings.cpp", "-Wl,--wrap=fopen", *quit_flags, *snapshot_flags, *native_flags, "-o", executable,
        ], check=True)
        cases = ["preferences-and-chord", "scaled", "unscaled-muted", "sound-off", "peer-timeout",
                     "capture-timeout", "bank-conflict", "lid-releases-wake-keys",
                     "native-input-release", "buffered-tiles", "native-display-callbacks"]
        if quit_enabled:
            cases += ["quit-shortcut", "quit-native-cancel", "quit-native-off",
                      "quit-quick-confirm", "quit-quick-cancel", "quit-chooser", "quit-native-dual-cancel"]
        if shortcut_bypass:
            cases += ["quit-shortcut-blocked"]
        if snapshots_enabled:
            cases += ["snapshot-save", "snapshot-load", "snapshot-missing",
                      "snapshot-disappeared", "snapshot-save-failed", "snapshot-load-failed",
                      "snapshot-load-muted", "snapshot-load-sound-off"]
        if native_actions:
            cases += ["reset-confirm", "reset-cancel", "native-menu-scaled", "native-menu-scale-off",
                      "native-menu-scale-on", "native-menu-pre-muted", "native-menu-sound-on",
                      "native-menu-sound-off", "native-menu-lid", "native-menu-quit"]
        for case in cases:
            subprocess.run([executable, case], check=True)
        if snapshots_enabled:
            begin = native.index("const int STATE_VERSION =")
            (Path(temp) / "native-snapshot.inc").write_text(native[begin:])
            snapshot_test = Path(temp) / "snapshot"
            subprocess.run([
                os.environ.get("CXX", "c++"), "-std=c++20", "-Wall", "-Wextra", "-Werror",
                "-I", tests, "-I", gameyob / "arm9/include", "-I", temp,
                tests / "snapshot.cpp", "-o", snapshot_test,
            ], check=True)
            subprocess.run([snapshot_test], cwd=temp, check=True)


if __name__ == "__main__":
    main()
