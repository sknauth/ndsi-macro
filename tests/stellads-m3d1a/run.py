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
        executable = Path(temp) / "frontend"
        subprocess.run([
            os.environ.get("CXX", "c++"), "-std=c++17", "-Wall", "-Wextra", "-Werror",
            "-I", tests, "-I", source, "-I", library / "include",
            tests / "frontend.cpp", library / "src" / "menu.cpp", library / "src" / "settings.cpp",
            library / "src" / "quit_policy.cpp",
            "-Wl,--wrap=fopen", "-o", executable,
        ], check=True)
        for case in ("routing", "swap-touch", "buffered-presentations", "macro-resume", "macro-game-resume",
                     "dual-back-muted", "dual-swapped-resume", "bank-conflict", "native-quit-off",
                     "native-quit-cancel", "savekey-busy-retry", "quick-menu-quit", "quit-hold",
                     "startup-quit-hold", "submenu-hold", "native-save", "native-load", "missing-save",
                     "busy-save", "reset-confirm", "reset-cancel", "native-panel"):
            subprocess.run([executable, case], check=True)
        path_test = Path(temp) / "snapshot-path"
        subprocess.run([
            os.environ.get("CXX", "c++"), "-std=c++17", "-Wall", "-Wextra", "-Werror", "-I", source,
            tests / "snapshot-path.cpp", source / "SaveStatePath.cpp", "-o", path_test,
        ], check=True)
        subprocess.run([path_test], cwd=temp, check=True)


if __name__ == "__main__":
    main()
