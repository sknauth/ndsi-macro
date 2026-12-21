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
        begin = native.index("bool serviceQuickMenuInput(bool eligible)")
        end = native.index("void forceReleaseKey(int key) {", begin)
        (Path(temp) / "native-input.inc").write_text(native[begin:end])
        display = (gameyob / "arm9/source/console.cpp").read_text()
        begin = display.index("void enableConsoleBacklight2()")
        end = display.index("void setupUnscaledScreens()", begin)
        (Path(temp) / "native-display.inc").write_text(display[begin:end])
        executable = Path(temp) / "frontend"
        subprocess.run([
            os.environ.get("CXX", "c++"), "-std=c++20", "-Wall", "-Wextra", "-Werror",
            "-I", tests, "-I", gameyob / "arm9/source", "-I", gameyob / "arm9/include",
            "-I", gameyob / "include", "-I", temp, "-I", library / "include", tests / "frontend.cpp",
            library / "src/menu.cpp", library / "src/settings.cpp", "-Wl,--wrap=fopen", "-o", executable,
        ], check=True)
        for case in ("preferences-and-chord", "scaled", "unscaled-muted", "sound-off", "peer-timeout",
                     "capture-timeout", "bank-conflict", "lid-releases-wake-keys",
                     "native-input-release", "buffered-tiles", "native-display-callbacks"):
            subprocess.run([executable, case], check=True)


if __name__ == "__main__":
    main()
