# GimliDS M2b — Quit lifecycle

M2b routes **QUIT GIMLIDS** in the main menu and the same emulator-wide shortcut through one quit path. Hold **L + R + D-Pad Down + B** for two seconds in Macro or dual-screen mode. In a native menu, assemble the combination together or press B last so a standalone B can retain its native Back action. The shortcut follows the documented [nds-bootstrap return-to-loader controls](https://wiki.ds-homebrew.com/nds-bootstrap/controls). GimliDS handles it itself. It is available during emulation, in native menus and in the file chooser once the emulator has started.

## Hardware validation

M2b is complete. The project owner reported **14 of 15 hardware regression checks passed** on `GimliDS-M2b-quit.nds`. Quit and cancel worked as intended. D64 persistence was untested in that initial run. The follow-up below records the additional observations.

### D64 persistence follow-up

| Drive mode | Owner's observation | Result |
| --- | --- | --- |
| Fast Drive | After quitting and restarting GimliDS, the owner remounted the image, loaded the directory, then loaded and ran the saved program. | PASS for this write and readback sequence. |
| True Drive | Loading the directory returned `?FILE NOT FOUND`. | Directory read failed. Saved-program readback and write persistence remain unverified. |

### Known UI limitations

- Invoking confirmation from gameplay switches the visible display to the keyboard view.
- The dialog title is reproducibly corrupted when rendered over the keyboard. Quit and cancel remain functional.
- The dialog renders correctly when invoked from the native main menu.

The shared libmacro dialog will address the gameplay view switch and corrupted title. Its hardware checks should cover gameplay, the keyboard and the native main menu.

## Configuration and controls

Use the same optional `/_nds/libmacro/settings.ini` on the active FAT volume as in [M2a](gimlids-m2.md#configuration). For example, to enable confirmation while inheriting the launcher Macro preference:

```ini
[meta]
format_version=1

[global]
macro_mode=inherit
confirm_quit=on
```

With `confirm_quit=on`, release the held buttons, then press **A** to quit or **B** to cancel. With `off`, missing configuration or an invalid, duplicate or unsupported setting, normal quit goes straight to the same storage checks and shutdown. TWiLight settings are only consulted for Macro Mode. **EXIT MENU** still closes the native menu.

## Implementation

- The existing display IRQ samples the chord and records a single request after 101 complete VBlank intervals at GimliDS's approximately 50 Hz display cadence. Releasing a chord button before the threshold restarts the hold. Once the full chord is seen by the foreground input filter, its buttons are consumed until released. The display IRQ performs no dialog or filesystem work. The native foreground input paths handle the request, independent of the emulated frame rate or Turbo.
- The shared foreground `RequestQuit()` pauses through the native C64/SID path only when the caller owns the pause. It draws over three rows of the existing sub-screen text tile map and routes that engine to the visible lower LCD when needed in Macro Mode. Cancel or a blocked write restores those tiles, LCD routing, brightness and the caller's prior pause state. The dialog waits for a new button press so the **B** in the shortcut and **A** from menu selection cannot answer it.
- The upstream menu previously called `exit(0)` from inside the emulation stack. The accepted path now returns through the existing C64 loop and destructors after checking writes. It closes the native Maxmod SID stream before deleting its renderer and returns `0` from `main` for SDK launcher handoff. ARM7 and the loader configuration use the established native paths.
- Quit completes pending EasyFlash `.ezf` and GMOD2 `.eep` writes through their existing formats. It honors the native EasyFlash write setting. Failed automatic cartridge writes remain eligible for retry at quit. Fast-drive images flush pending BAM updates and block shutdown while the guest has an open writable file. A mounted writable True Drive image must reach the native 1541 idle state before shutdown. Reported write failures leave the emulator open, even when confirmation is off. Failed sector writes remain associated with the mounted image until it is ejected or replaced. Native cartridge files retain their existing direct-write behavior. M2b does not add atomic file replacement, force a save state or write unsaved settings on quit.
- The new quit module uses existing input, text and audio facilities. The native keyboard polling and quit request retain explicit call boundaries so link-time optimization cannot pull the menu and storage paths into the limited ARM9 ITCM region.

## Host regression tests

From the project checkout, run the suite against the sibling M2b checkout. The prerequisites are Linux, Python 3 and a C++17 compiler with a GNU-compatible `--wrap` linker. Set `CXX` to select the host compiler.

```bash
python3 tests/gimlids-m2b/run.py ../GimliDS
```

On 2026-12-15 with GCC 14.2.0 and Python 3.13.5, all **27 configuration cases**, **five M2a hotkey sequences** and **six quit scenarios** passed. The six scenarios cover the uninterrupted hold and release rules, Macro cancellation and display restoration, dual-screen cancellation from a paused menu, a confirmed menu quit, retry after a cartridge write failure, and blocked shutdown for both drive paths. The original 17 configuration cases and five input sequences also passed against the archived M2a revision `722699beebf1c42698558d5abe863287807d4e66`.

The runner compiles the production configuration and quit implementation. It also compiles the cartridge debounce and retry methods extracted from `Cartridge.cpp`. The harness supplies hardware, native display and storage interfaces. The device report above records hardware behavior. The [outstanding validation](#outstanding-validation) tracks coverage still open.

## Hardware-test build

Artifact `GimliDS-M2b-quit.nds` is in the GimliDS checkout. Its source is recorded in [GimliDS commit `af37c6a`](https://github.com/sknauth/GimliDS/commit/af37c6a8ed087fb0a45c4f0af07dd4949b9527da) on `m2/quit-lifecycle`, based on M2a revision `722699beebf1c42698558d5abe863287807d4e66`. The [pinned legacy Docker build](gimlids.md#legacy-build-and-repeatability) ran in an isolated source copy mounted at `/src`.

- Build SDK was devkitARM r65-1 with GCC 14.2.0, libnds 1.8.3-1, libfat-nds 1.1.5-1, Maxmod 1.0.15-1 and ndstool 2.3.1-1.
- SHA-256 of the NDS is `105f351d19b47597c146c03138785c2350fa8e12180b39736f17479379881817`.
- SHA-256 of the sorted `arm9/source` file checksum list is `2ddd5bf65dd93293a9716c03c1afda2c8b6f1b4c150643c843e001a266b3a82e`. From the GimliDS checkout run `find arm9/source -type f -print0 | LC_ALL=C sort -z | xargs -0 sha256sum | sha256sum` to compare source trees.
- The packed ARM7 payload matched M2a revision 2 byte-for-byte. The updated ARM9 payload is 852,324 bytes. The only final build warning was the LTO wrapper's serial compilation notice.

## Hardware regression procedure

Use the same BIOS and test media as M2a. Make disposable copies of disks and cartridge saves for write tests. Record the device, launcher, configuration, artifact SHA-256 and outcome for each run.

1. On a DSi XL Macro, leave `confirm_quit` absent, then repeat with explicit `off`. Quit through the shortcut and **QUIT GIMLIDS**. Check launcher return and relaunch in each case. With the shortcut, try a short hold and an interrupted hold first to verify neither quits. Repeat the two-second hold with Turbo active and check that timing remains approximately the same.
2. With `confirm_quit=on`, try the shortcut in both Macro views and through the main menu, disk/cart menus, options and file chooser. Check that the dialog is visible on the lower screen and waits for release. Cancel with **B**, verify the exact view, selection, input and SID audio resume, then accept with a fresh **A** and verify launcher return. Repeat the menu-based quit and exercise **EXIT MENU** separately.
3. On intact dual-screen hardware, repeat both entry points with confirmation enabled and disabled. Check cancellation with both native LCD Swap positions, normal input behavior afterward and a successful return. If supported, verify lid sleep/wake during a partial hold before trying a fresh hold.
4. With known writable media, verify an EasyFlash save and a GMOD2 EEPROM save made shortly before quit. Restart the emulator and read them back. To check a write failure, use a test volume prepared with a directory at the cartridge's expected save-file path. Verify that the error is visible with confirmation off and that dismissing it returns to the emulator. The host suite checks retry after the storage error clears.
5. In fast-drive mode, test ending a C64 file write normally and verify the resulting image after quit. Also try quitting with a guest output file open, then close it and retry. In True Drive mode, try quitting while the guest is busy and again after the drive goes idle. Verify both disk images on a PC. Observe the launcher's resulting LCD and backlight state after a successful exit.

## Outstanding validation

- Reproduce True Drive's directory read error and complete the write and readback sequence. Exercise an open writable C64 file in Fast Drive and a busy True Drive with retry after the drive goes idle. Use disposable images.
- Keep detailed EasyFlash and GMOD2 save readback and storage error-path coverage open where individual results have yet to be recorded.
- Retain the roadmap's outstanding checks for intact dual-screen hardware and LCD Swap, backlight and lid sleep/wake, standalone startup, SD and flashcard configurations, other launcher environments, and matched pacing and SID audio. The [M2a procedure](gimlids-m2.md#hardware-regression-procedure) covers the earlier regressions.
