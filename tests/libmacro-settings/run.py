#!/usr/bin/env python3
"""Exercise production libmacro settings storage and UI without a DS SDK."""

import os
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory


def main():
    tests = Path(__file__).resolve().parent
    library = tests.parent.parent / "libmacro"
    with TemporaryDirectory(prefix="libmacro-settings-") as temp:
        exe = Path(temp) / "settings"
        subprocess.run([
            os.environ.get("CXX", "c++"), "-std=c++17", "-Wall", "-Wextra", "-Werror",
            "-DARM9", "-I", tests / "stubs", "-I", library / "include",
            tests / "settings.cpp", library / "src/settings.cpp",
            library / "src/menu.cpp",
            *[f"-Wl,--wrap={name}" for name in ("fopen", "fclose", "mkdir", "rename", "unlink")],
            "-o", exe,
        ], check=True)
        subprocess.run([exe], cwd=temp, check=True)


if __name__ == "__main__":
    main()
