#!/usr/bin/env python3
"""Run the GimliDS M2a and M2b host regressions before or after extraction."""

import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory


def build_quit_test(source, tests, build, compiler, extra_sources):
    # Compile Quit.cpp unchanged. Provide only the SDK and emulator interfaces
    # it calls, while resolving its own headers from the production source tree.
    (build / "nds").mkdir()
    (build / "nds.h").write_text('#include "platform.h"\n', encoding="utf-8")
    (build / "nds" / "ndstypes.h").write_text('#include "platform.h"\n', encoding="utf-8")
    for header in ("sysdeps.h", "C64.h", "Cartridge.h", "Display.h", "IEC.h", "1541gcr.h", "main.h"):
        (build / header).touch()
    shutil.copyfile(source / "Quit.cpp", build / "Quit.cpp")
    overlay = source / "FrontendOverlay.cpp"
    if overlay.is_file():
        shutil.copyfile(overlay, build / "FrontendOverlay.cpp")
        extra_sources = [*extra_sources, build / "FrontendOverlay.cpp"]
    native_actions = source / "NativeActions.cpp"
    if native_actions.is_file():
        for header in ("diskmenu.h", "1541d64.h", "mainmenu.h"):
            (build / header).touch()
        shutil.copyfile(native_actions, build / "NativeActions.cpp")
        extra_sources = [*extra_sources, build / "NativeActions.cpp"]

    cartridge = (source / "Cartridge.cpp").read_text(encoding="utf-8")
    start = cartridge.index("void Cartridge::CartFrame(void)")
    end = cartridge.index("// ===", start)
    (build / "cart_pending.inc").write_text(cartridge[start:end], encoding="utf-8")

    executable = build / "quit"
    subprocess.run(
        [*compiler, "-I", build, "-I", tests, "-I", source, build / "Quit.cpp",
         tests / "quit.cpp", *extra_sources, "-o", executable], check=True,
    )
    return executable


def run_snapshot_test(source, tests, build, compiler):
    c64 = (source / "C64.cpp").read_text(encoding="utf-8")
    sections = []
    for start, end in (
        ("static bool ReadSnapshotBlock", "/*\n *  Save 1541 state"),
        ("bool C64::LoadREUState", "/*\n *  Save 1541 GCR state"),
        ("bool C64::Load1541JobState", "bool C64::HasSnapshotMedia"),
        ("bool C64::SaveSnapshot", "/*\n *  C64_GP32.i"),
    ):
        first = c64.index(start)
        sections.append(c64[first:c64.index(end, first)])
    (build / "native_snapshot.inc").write_text("\n".join(sections), encoding="utf-8")
    executable = build / "snapshot"
    subprocess.run([*compiler, "-I", build, tests / "snapshot.cpp", "-o", executable], check=True)
    subprocess.run([executable], cwd=build, check=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("gimlids", type=Path, help="path to the GimliDS source checkout")
    parser.add_argument("--libmacro", type=Path, help="libmacro directory for M3a and later")
    args = parser.parse_args()
    checkout = args.gimlids.resolve()
    source = checkout / "arm9" / "source"
    tests = Path(__file__).resolve().parent
    m2a = tests.parent / "gimlids-m2a"
    compiler = [os.environ.get("CXX", "c++"), "-std=c++17", "-Wall", "-Wextra", "-Werror"]
    m2a_command = [sys.executable, m2a / "run.py", checkout]
    settings_sources = [source / "MacroMode.cpp"]
    quit_sources = []
    if args.libmacro:
        library = args.libmacro.resolve()
        m2a_command += ["--libmacro", library]
        compiler += ["-I", library / "include"]
        settings_sources.append(library / "src" / "settings.cpp")
        quit_sources.append(library / "src" / "quit_policy.cpp")
    m3b = (source / "FrontendOverlay.cpp").is_file()
    m3c = (source / "NativeActions.cpp").is_file()
    shortcut_bypass = m3b and "QuitOrigin::HeldShortcut" in (source / "Quit.cpp").read_text()
    if shortcut_bypass:
        compiler.append("-DTEST_SHORTCUT_BYPASS")
    if m3b:
        if not args.libmacro:
            parser.error("--libmacro is required for the M3b checkout")
        compiler.append("-DGIMLIDS_M3B")
        quit_sources.extend([library / "src" / "menu.cpp", library / "src" / "settings.cpp"])
        menu_source = (library / "src/menu.cpp").read_text()
        if "X:OPTIONS" in menu_source:
            compiler.append("-DTEST_OPTIONS_PAGE")
        if "A OR B: DISMISS" in menu_source:
            compiler.append("-DTEST_DISMISS_DIALOG")
    if m3c:
        compiler.append("-DGIMLIDS_M3C")

    try:
        subprocess.run(m2a_command, check=True)
        with TemporaryDirectory(prefix="gimlids-m2b-") as temp:
            build = Path(temp)
            settings = build / "settings"
            subprocess.run(
                [*compiler, "-DGIMLIDS_M2B", "-I", source, *settings_sources,
                 m2a / "settings.cpp", "-Wl,--wrap=fopen", "-o", settings], check=True,
            )
            subprocess.run([settings], cwd=build, check=True)

            quit_test = build_quit_test(source, tests, build, compiler, quit_sources)
            cases = ["hold", "macro-cancel", "dual-cancel-paused", "menu-confirm",
                     "cartridge-retry", "disk-errors"]
            if m3b:
                cases += ["macro-keyboard", "quick-resume", "quick-quit"]
                menu = build / "menu"
                subprocess.run([*compiler, tests.parent / "libmacro-menu" / "menu.cpp",
                                library / "src" / "menu.cpp", library / "src" / "settings.cpp",
                                "-o", menu], check=True)
                subprocess.run([menu], cwd=build, check=True)
            if m3c:
                cases += ["snapshot-context", "snapshot-actions", "reset-action", "emulator-menu"]
                run_snapshot_test(source, tests.parent / "gimlids-m3c", build, compiler)
            if shortcut_bypass:
                cases += ["hold-with-confirm-on", "shortcut-blocked"]
            for case in cases:
                subprocess.run([quit_test, case], cwd=build, check=True)
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        parser.exit(1, f"GimliDS M2b host regression failed. {error}\n")


if __name__ == "__main__":
    main()
