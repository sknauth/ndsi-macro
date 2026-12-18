#!/usr/bin/env python3
"""Compile and run the host regressions against a supplied GimliDS checkout."""

import argparse
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory


def extract_input_filter(display):
    # Keep the SDK-independent part of PollKeyboard verbatim. Stop before
    # the native keyboard matrix and LCD routing calls.
    source = display.read_text(encoding="utf-8")
    start = "        const u32 held = keys;\n"
    end = "            for (int key = 0; key < 256; ++key)\n"
    _, function, body = source.partition("void C64Display::PollKeyboard(")
    body = body.partition("\nvoid C64Display::InitColors(")[0]
    _, start_found, tail = body.partition(start)
    filter_body, end_found, _ = tail.partition(end)
    if not (function and start_found and end_found):
        raise ValueError(f"Input filter moved in {display}. Update the host harness for this revision.")
    return start_found + filter_body


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("gimlids", type=Path, help="path to the GimliDS source checkout")
    parser.add_argument("--libmacro", type=Path, help="libmacro directory for M3a and later")
    args = parser.parse_args()
    source = args.gimlids.resolve() / "arm9" / "source"
    tests = Path(__file__).resolve().parent
    compiler = os.environ.get("CXX", "c++")
    flags = ["-std=c++17", "-Wall", "-Wextra", "-Werror"]
    library = args.libmacro.resolve() if args.libmacro else None

    try:
        print(f"Testing GimliDS sources in {source}", flush=True)
        with TemporaryDirectory(prefix="gimlids-m2a-") as temp:
            build = Path(temp)
            settings_sources = [source / "MacroMode.cpp"]
            hotkey_sources = [tests / "hotkey.cpp"]
            if library:
                flags += ["-DGIMLIDS_LIBMACRO", "-I", library / "include"]
                settings_sources.append(library / "src" / "settings.cpp")
                hotkey_sources.append(library / "src" / "input.cpp")
            else:
                (build / "macro_input_filter.inc").write_text(
                    extract_input_filter(source / "Display.cpp"), encoding="utf-8"
                )
            settings = build / "settings"
            hotkey = build / "hotkey"
            subprocess.run(
                [compiler, *flags, "-I", source, *settings_sources,
                 tests / "settings.cpp", "-Wl,--wrap=fopen", "-o", settings],
                check=True,
            )
            subprocess.run([settings], cwd=build, check=True)
            subprocess.run(
                [compiler, *flags, "-I", build, *hotkey_sources, "-o", hotkey],
                check=True,
            )
            subprocess.run([hotkey], cwd=build, check=True)
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        parser.exit(1, f"GimliDS M2a host regression failed. {error}\n")


if __name__ == "__main__":
    main()
