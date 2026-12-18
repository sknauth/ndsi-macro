# GimliDS M3c — Native Quick Menu actions

The published candidate passed the host regressions and native build. M3c remains open for hardware acceptance and joint architectural and implementation review.

## Implementation

- The GimliDS adapter in `NativeActions.cpp` connects Save State, Load State, Reset and Emulator Menu. The native main menu uses the same snapshot and reset handlers. `libmacro` provides the menu and shared dialog with the caller's confirmation labels. Snapshot serialization and emulation state stay in GimliDS.
- Snapshot names remain `sav/<media stem>.gss` relative to the native working directory. The cartridge or injected PRG takes precedence over drive 8. Both paths use the same bounded filename construction. It requires ready media, a terminated filename with a three-character extension, and room for the prefix and terminator. Load State is enabled in Quick Menu only when the matching regular file exists. Delayed or unsuccessful cartridge or PRG loading leaves snapshot actions unavailable. Drive 8 readiness comes from the active native drive backend.
- Snapshot operations run with the guest paused. Success displays a message and returns to the previous view. Failure displays an error and returns to the invoking menu. Invalid headers, versions or flags are rejected before applying component state. If loading fails after application starts, GimliDS restores drive preferences if they changed, performs the native recovery reset and reports that reset. The loader checks compressed lengths, decoder results, drive paths, required data and the final VIC reread. Save checks the native component results and buffered close, including True Drive data.
- The version 4 `.gss` layout and native direct write behavior are retained. A failed save can leave an incomplete file or overwrite an earlier state. Loading is not transactional after component application begins and a recovery reset does not roll back external disk or cartridge writes. Use the same media and compatible native configuration as when the state was saved.
- Reset always requests shared confirmation. Accept removes the cartridge, patches the KERNAL for the current drive mode and resets the C64. Cancel leaves the guest unchanged and returns to Quick Menu or the native main menu, depending on the entry point.
- Emulator Menu calls the existing native main menu while Quick Menu owns the pause. The adapter temporarily routes the sub engine to the visible lower LCD in Macro gameplay and restores the previous routing, keyboard presentation, dimming and input on return. A native LCD Swap selected in dual-screen mode is retained. When Quick Menu opens over a native menu or submenu, Resume and Quit remain available. The four M3c entries stay disabled until that native context ends, so the main menu cannot recurse and the guest is not reset or loaded while native preferences or media selection are in progress.

## Host verification

Run from the matching project checkout with the corresponding GimliDS source beside it:

```bash
python3 tests/gimlids-m2b/run.py ../GimliDS --libmacro libmacro
```

Linux with GCC 14.2.0 and Python 3.13.5 passed **53 checks** across 27 configuration cases, five Macro display sequences, four shared menu and dialog scenarios, 13 lifecycle and adapter scenarios, and four snapshot I/O scenarios. The runner also ran the original 17-case configuration subset. The updated runner passed all 45 existing checks against the archived M3b pair. M3c adapter cases cover missing and pending media, filename bounds and precedence, menu availability, successful and failed snapshots, reset cancellation and call order, and native menu routing and restoration. The snapshot harness compiles production I/O and decoder checks with emulated chip and decoder boundaries. Device media, snapshot contents and hardware timing remain hardware checks.

## Native build and provenance

[Download GimliDS-M3c-native-actions.nds](https://github.com/sknauth/GimliDS/raw/5f5bcc19f656964a64b5c06c43d1827663825c48/GimliDS-M3c-native-actions.nds). The binary is on GimliDS `test-builds/m3c` at `5f5bcc19f656964a64b5c06c43d1827663825c48`.

| Input | Exact revision |
| --- | --- |
| GimliDS `m3c/native-actions` | [`88c4712ff29d072ac27c2176adad56119461dea4`](https://github.com/sknauth/GimliDS/commit/88c4712ff29d072ac27c2176adad56119461dea4) |
| ndsi-macro `main`, libmacro and host tests | [`902c5ba4e3960b8e1eb369303311e69fb880a616`](https://github.com/sknauth/ndsi-macro/commit/902c5ba4e3960b8e1eb369303311e69fb880a616) |

- NDS SHA-256 `dbc7671ad07b617a1aa1aaa156afc1b12e5185a0ebca563614b55276eaf6df2f`.
- Built from isolated source copies with the [pinned Docker command](gimlids-m3a.md#native-build) and the same SDK as [M3b](gimlids-m3b.md#native-build-and-provenance). The only final build warning was the LTO wrapper's serial compilation notice, also present in M3b.

| Native metric | M3b | M3c |
| --- | ---: | ---: |
| ARM9 payload | 854,700 bytes | 830,868 bytes |
| ARM7 payload | 29,540 bytes | 29,540 bytes, byte-for-byte identical |
| ARM9 ITCM section | 31,376 bytes | 31,360 bytes |

## Hardware acceptance scope

Verify the NDS checksum and record the results against `HWR-GIM-14` through `HWR-GIM-18` in the [hardware regression suite](../testing/hardware-regression.md#gimlids). Compare on DSi XL Macro and intact dual-screen hardware. Recheck `HWR-CAP-10`, `HWR-CAP-13` and `HWR-GIM-13` for adjacent pause, quit and display behavior. Use disposable snapshot and media fixtures for error cases. Retain the [earlier outstanding checks](gimlids-m3b.md#remaining-hardware-validation) separately.
