#!/usr/bin/env python3
"""Run GimliDS M2a and M2b host regressions against a supplied M2b checkout."""

import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory


def build_quit_test(source, tests, build, compiler):
    # Compile Quit.cpp unchanged. Provide only the SDK and emulator interfaces
    # it calls, while resolving its own headers from the production source tree.
    (build / "nds").mkdir()
    (build / "nds.h").write_text('#include "platform.h"\n', encoding="utf-8")
    (build / "nds" / "ndstypes.h").write_text('#include "platform.h"\n', encoding="utf-8")
    for header in ("sysdeps.h", "C64.h", "Cartridge.h", "Display.h", "IEC.h", "1541gcr.h", "main.h"):
        (build / header).touch()
    shutil.copyfile(source / "Quit.cpp", build / "Quit.cpp")

    cartridge = (source / "Cartridge.cpp").read_text(encoding="utf-8")
    start = cartridge.index("void Cartridge::CartFrame(void)")
    end = cartridge.index("// ===", start)
    (build / "cart_pending.inc").write_text(cartridge[start:end], encoding="utf-8")

    executable = build / "quit"
    subprocess.run(
        [*compiler, "-I", build, "-I", tests, "-I", source, build / "Quit.cpp",
         tests / "quit.cpp", "-o", executable], check=True,
    )
    return executable


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("gimlids", type=Path, help="path to the GimliDS M2b source checkout")
    checkout = parser.parse_args().gimlids.resolve()
    source = checkout / "arm9" / "source"
    tests = Path(__file__).resolve().parent
    m2a = tests.parent / "gimlids-m2a"
    compiler = [os.environ.get("CXX", "c++"), "-std=c++17", "-Wall", "-Wextra", "-Werror"]

    try:
        subprocess.run([sys.executable, m2a / "run.py", checkout], check=True)
        with TemporaryDirectory(prefix="gimlids-m2b-") as temp:
            build = Path(temp)
            settings = build / "settings"
            subprocess.run(
                [*compiler, "-DGIMLIDS_M2B", "-I", source, source / "MacroMode.cpp",
                 m2a / "settings.cpp", "-Wl,--wrap=fopen", "-o", settings], check=True,
            )
            subprocess.run([settings], cwd=build, check=True)

            quit_test = build_quit_test(source, tests, build, compiler)
            for case in ("hold", "macro-cancel", "dual-cancel-paused", "menu-confirm",
                         "cartridge-retry", "disk-errors"):
                subprocess.run([quit_test, case], cwd=build, check=True)
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        parser.exit(1, f"GimliDS M2b host regression failed. {error}\n")


if __name__ == "__main__":
    main()
