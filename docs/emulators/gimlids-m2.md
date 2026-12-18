# GimliDS M2a — Native Macro Mode

M2a is complete. The project owner reported that all nine revision 2 hardware regression tests passed on a Nintendo DSi XL Macro. The validated test build is `GimliDS-M2-Macro-r2.nds`. Its source is recorded in [GimliDS commit 722699b](https://github.com/sknauth/GimliDS/commit/722699beebf1c42698558d5abe863287807d4e66) on `m2/native-macro`, based on `667388958406896e40b220f55541c26943eabb5c`. Compare it with the [unmodified GimliDS baseline](gimlids.md).

## Controls and display

- The intro and both C64 views use the lower LCD in Macro Mode. After the intro, startup without loaded content shows the native touch keyboard. When direct-content launch is implemented, a successfully loaded title should start in the C64 picture view. An argument currently only selects the media directory.
- The provisional display hotkey is **L + START**. Hold L and tap START to switch between the keyboard and C64 picture. Keep L held and tap START again to switch back.
- Use the keyboard's C= key for the main menu, the disk icon for D64 files, and the cartridge icon for CRT and PRG files. Use the existing button controls in menus and file selection. Returning from a menu restores the keyboard view. The C64 runs in the keyboard view so it can receive typed keys. Its picture is visible again when you toggle back.
- A fresh START press with L held and no other buttons down switches views. If START is held with L, START is consumed through its release, including when L is released first or another button prevents the switch. Touch is accepted on the keyboard view. A stylus held across a view switch must be lifted before it can type. Buttons held when a menu closes are filtered until release. START by itself retains native autoload, SELECT retains its native action, and L+R retains turbo.
- Both graphics engines retain their native resources. The foreground C64 frame callback uses the SDK's LCD routing calls after waiting for VBlank. Startup requests upper-backlight off through the existing libnds power service. The native LCD Swap menu action is available in dual-screen mode.

## Configuration

At startup, GimliDS uses the active FAT volume selected by libfat after mounting and before the emulator changes to its media directory. An optional manual configuration goes at `/_nds/libmacro/settings.ini` on that volume.

```ini
[meta]
format_version=1

[global]
macro_mode=on
```

`on` and `off` are explicit overrides. `inherit`, a missing setting or file, an invalid value, a duplicate setting, or an unsupported schema delegates to `[SRLOADER] MACRO_MODE` in `/_nds/TWiLightMenu/settings.ini` on the same volume. TWiLight values `1` and `0` select on and off. Built-in fallback is off. Both files are read-only to GimliDS. The effective device selection on hardware remains a test item, especially with both SD and a flashcard inserted. [libfat 1.1.5 device selection](https://github.com/devkitPro/libfat/blob/v1.1.5/source/libfat.c#L137-L195)

Normal quit uses the upstream menu action and SDK exit.

## Hardware validation

| Build | Hardware | Reported result |
| --- | --- | --- |
| `GimliDS-M2-Macro.nds` | DSi XL Macro, launched from TWiLight Menu++ | Native Macro integration functional. **EXIT MENU** worked as intended. **QUIT GIMLIDS** returned to TWiLight Menu++. |
| `GimliDS-M2-Macro-r2.nds` | DSi XL Macro | **PASS, 9 of 9 revision 2 regression tests.** The project owner supplied the aggregate result. |

The initial build's SHA-256 was `299e57ea0d8b2599802a466ce438a2cf95f35c286489b92bcc55fbdb0ea0e5a4`. Revision 2 refined the L + START shortcut, starts in the native keyboard view when no content is loaded, and removed the keyboard hint.

## Build and verification

The clean sequential build used the root Makefile with the [pinned legacy Docker command](gimlids.md#legacy-build-and-repeatability) in an isolated source copy mounted at `/src`. The image was `devkitpro/devkitarm@sha256:a998edf6b06416b5c053edbcd879abfa22b1b88e9cd3f267f5c4ee9fec71a93a`. Tool versions were devkitARM r65-1 with GCC 14.2.0, libnds 1.8.3-1, libfat-nds 1.1.5-1, maxmod-nds 1.0.15-1 and ndstool 2.3.1-1.

- SHA-256 of `GimliDS-M2-Macro-r2.nds` is `745e56dc0e99f395f56931d37dba5d19a3c587d7abf9cb4430f7d05f38ed61b4`.
- Both CPU targets compiled and the NDS image was packaged. The only build warning was the LTO wrapper's serial compilation notice.
- The packed ARM7 payload matched the baseline byte-for-byte. The updated ARM9 payload is 847,784 bytes.
- Five simulated host input sequences passed for the shortcut filter, including repeated START taps with L held, releasing L before START, extra buttons, touch and normal START. This check supplied input snapshots directly.
- In the initial build, seventeen host cases passed for override precedence, inheritance, default values, malformed and duplicate settings, unsupported schemas, line bounds and read-only file access. This check supplied temporary file fixtures and did not exercise the console's FAT mounts.

## Host regression tests

The original 17 configuration cases and five input sequences are preserved in [`tests/gimlids-m2a`](../../tests/gimlids-m2a). Run them on Linux with Python 3 and a C++17 compiler using a linker that supports `--wrap` (such as GNU ld). The runner defaults to `c++`. Set `CXX` to select another compiler executable.

From the project checkout, use the GimliDS revision shown below to reproduce the M2a result. Pass the path to any candidate GimliDS checkout to run against its current source during integration review.

```bash
git -C ../GimliDS rev-parse HEAD  # Expected for M2a: 722699beebf1c42698558d5abe863287807d4e66
python3 tests/gimlids-m2a/run.py ../GimliDS
```

The configuration tests compile `MacroMode.cpp` and call `LoadMacroMode()`. They intercept `fopen` to supply temporary fixtures, require the production paths to be opened for reading, and check when TWiLight settings are consulted. The input harness compiles the shortcut filter extracted directly from `C64Display::PollKeyboard` in `Display.cpp`. It supplies held and newly pressed buttons, and simulates previously blocked buttons for the menu-return sequence. If an upstream merge moves the extraction boundaries, the runner fails and the harness needs review. The suite covers preference parsing and dispatch policy. FAT mount selection, the DS key scan, C64 keyboard matrix, LCD routing and actual menu transitions still require device verification.

On 2026-12-15, the persisted suite passed **17 of 17 configuration cases** and **5 of 5 input sequences** against M2a revision `722699beebf1c42698558d5abe863287807d4e66` on Linux with GCC 14.2.0 and Python 3.13.5. The existing revision 2 NDS matched the SHA-256 recorded above. The nine hardware passes remain the project owner's earlier validation.

## Hardware regression procedure

Repeat the display, input and startup checks using the [shared hardware regression suite](../testing/hardware-regression.md). The [GimliDS cases](../testing/hardware-regression.md#gimlids) `HWR-GIM-01` through `HWR-GIM-05` capture the native M2a scenarios. Select launcher, menu, pacing, screen, preference and sleep variants from the general and capability-dependent sections as appropriate.

## Outstanding validation

- Verify normal dual-screen operation on intact hardware, including native LCD Swap and controls.
- Check upper-backlight behavior where observable through startup, view changes and launcher handoff. Check lid sleep and wake in both Macro views on supported hardware.
- Verify standalone startup and preference resolution on SD and flashcard, including both devices present, explicit on/off overrides, inheritance, and fallback with both INIs absent.
- Compare pacing, responsiveness and SID audio with the unmodified baseline under matched conditions. Record detailed media and BIOS error-path checks where results are still outstanding.
- Verify native launcher handoff in other supported launch environments. The initial DSi XL Macro return to TWiLight Menu++ is recorded above.

See [M2b](gimlids-m2b.md) for global quit confirmation, the native quit shortcut and checked shutdown writes.
