# GimliDS M3a — Extract libmacro

M3a is complete. It moves the policy already exercised by M2b into `libmacro`. The published candidate passed the host suites, native build and the agreed hardware acceptance against the [M2b baseline](gimlids-m2b.md). The architecture review is complete and accepted.

## Architecture and files

| Files | Role |
| --- | --- |
| `libmacro/include/libmacro/settings.h`, `libmacro/src/settings.cpp` | Read the existing global and TWiLight files and return the effective Macro Mode and quit confirmation preferences. The caller mounts and selects the volume first. |
| `libmacro/include/libmacro/input.h`, `libmacro/src/input.cpp` | Filter held and newly pressed buttons for the existing display shortcut. Reserve START through release and carry held touch and menu input suppression across a transition. The caller supplies its key masks. |
| `libmacro/include/libmacro/quit.h`, `libmacro/src/quit_policy.cpp` | Hold timing, key filtering, confirmation and pause ownership, checking pending writes and gating accepted quit. GimliDS supplies the key chord, VBlank interval count and callbacks for pause, confirmation, flush and error display. The VBlank IRQ samples input. The foreground executes the callbacks. |
| `GimliDS/arm9/source/MacroMode.cpp`, `Display.cpp`, `Quit.cpp` | Adapt the existing startup, frame input and quit paths. The native code owns LCD routing, keyboard matrix and touch handling, dialog tile rendering, SID pause and resume, disk and cartridge writers, and SDK shutdown. |
| `GimliDS/arm9/Makefile`, `GimliDS/arm9/source/QuitHold.h` | Compile the library sources with the existing ARM9 flags. The library quit controller replaces the fork-local hold counter header. |
| `tests/gimlids-m2a/hotkey.cpp`, `tests/gimlids-m2a/run.py`, `tests/gimlids-m2b/run.py` | Reuse the same fixtures on the archived M2b source and on the extracted implementation. The M3a runner compiles the display filter directly and links the library into the real GimliDS settings and quit adapters. |
| `AGENTS.md`, `README.md`, `ROADMAP.md`, `docs/analysis/`, `docs/emulators/` | Record M3 staging, Quick Menu and input decisions, D64 follow-up, and verification instructions. |

The library uses the C++ standard library and C file I/O. The ARM9 Makefile compiles its sources for the target so that the host test and DS build share the same implementation. The default assumes sibling checkouts. `LIBMACRO_DIR` can point to an absolute path when the library is elsewhere. The shared Quick Menu and confirmation renderer are scheduled for M3b. The existing renderer retains the [M2b UI limitations](gimlids-m2b.md#known-ui-limitations).

## Accepted architecture review

- **Version binding.** Each emulator will reference a specific compatible libmacro revision as the integrations mature. M3a supplies source from the sibling checkout and records both exact commit SHAs for the candidate. The mechanism for enforcing the dependency revision in future builds is an open implementation decision.
- **C and C++ interoperability.** Keep the implementation and current GimliDS interface in C++. Add a narrow C-compatible boundary if a C caller needs one, with C linkage and types usable from C. Keep C++ implementation types behind that boundary. M3a establishes neither a C API nor a binary ABI promise.
- **Common hotkeys.** Centralize shared hotkey definitions and recognition policy in libmacro as that functionality is extracted. Emulator adapters keep physical input sampling and native mappings and resolve conflicts at their integration points. M3a preserves the M2 bindings. The provisional L+R+SELECT Quick Menu chord remains subject to [conflict review](../analysis/input.md#quick-menu-hotkey-candidate).

## Host verification

From `ndsi-macro`, with Linux, GCC 14.2.0 and Python 3.13.5 for this run:

```bash
python3 tests/gimlids-m2b/run.py ../GimliDS --libmacro libmacro
```

| Source under test | Configuration | Display shortcut | Quit lifecycle |
| --- | --- | --- | --- |
| M2b archive at `af37c6a8ed087fb0a45c4f0af07dd4949b9527da` | 27 passed | 5 passed | 6 passed |
| M3a extraction | 27 passed | 5 passed | 6 passed |

The runner also ran the original 17-case configuration subset. The six quit scenarios include hold and rearming behavior, Macro cancellation, cancellation while already paused, menu confirmation, retry after a cartridge write failure, and blocked shutdown for the two disk paths. The host harness supplies the DS hardware and storage boundaries.

The M3a suite was rerun from Git archives of the exact source revisions listed below and passed with the same results. The committed build inputs matched the isolated native build source files byte for byte.

## Native build

The local hardware-test artifact is `GimliDS-M3a-libmacro.nds`. Use the following pair of source revisions with the [legacy SDK and toolchain](gimlids.md#legacy-build-and-repeatability).

| Source | Branch | Exact revision |
| --- | --- | --- |
| GimliDS frontend and native build | `m3a/libmacro` | [`7f4bbc0cbbcaf0d32d03bb37ba9a6b5829e2e163`](https://github.com/sknauth/GimliDS/commit/7f4bbc0cbbcaf0d32d03bb37ba9a6b5829e2e163) |
| `ndsi-macro` library and host regressions | `main` | [`e760a7b854761db77d74e3008c8c5a6dfd8d9c85`](https://github.com/sknauth/ndsi-macro/commit/e760a7b854761db77d74e3008c8c5a6dfd8d9c85) |

In an isolated GimliDS copy, set `LIBMACRO_DIR` to the `libmacro` directory from the matching `ndsi-macro` revision and run the pinned build.

```bash
docker run --rm \
  --user "$(id -u):$(id -g)" \
  -e HOME=/tmp \
  -v "$PWD:/src" \
  -v "$LIBMACRO_DIR:/ndsi-macro/libmacro:ro" \
  -w /src \
  devkitpro/devkitarm@sha256:a998edf6b06416b5c053edbcd879abfa22b1b88e9cd3f267f5c4ee9fec71a93a \
  sh -c 'make clean && make -j1'

sha256sum GimliDS.nds
```

- SHA-256 of the NDS is `2af9fcfa74df194fbc1dd9a9aa13250877a4916c8a257184a6a51f497bdda20b`.
- The packed ARM7 payload is identical to M2b. ARM9 grew from 852,324 to 852,372 bytes. The ARM9 ITCM section stayed at 31,328 bytes. The only build warning was the LTO wrapper's serial compilation notice.
- The sorted file-checksum list for `arm9/source` and `arm9/Makefile` has SHA-256 `0142b29e8b80f8ede660997d678e74343bba6ec501e15996a4daf602b8f76f4d`. The list for `libmacro/` has SHA-256 `8f7ed53637f5ae41ba0fb2515d674af3a2d490d2fccb674628ee5baa9135d925`. Compute each from its repository root with `find <paths> -type f -print0 | LC_ALL=C sort -z | xargs -0 sha256sum | sha256sum`.

## Hardware acceptance

The project owner reported **17 of 17 M3a hardware checks passed** on a Nintendo DSi XL Macro with `GimliDS-M3a-libmacro.nds`. This is the aggregate result for the M3a run. The report did not supply individual case results against the new catalog IDs. The accepted scope is functional equivalence to M2b on that device.

For a repeat run, use the [hardware regression suite](../testing/hardware-regression.md) and its [baseline comparison](../testing/hardware-regression.md#baseline-comparison) guidance. The [previously outstanding M2a](gimlids-m2.md#outstanding-validation) and [M2b checks](gimlids-m2b.md#outstanding-validation) remain open, including True Drive persistence, intact dual-screen coverage, other launch and storage configurations, and detailed media and error-path checks where results remain outstanding.
