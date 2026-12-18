# GimliDS M3b — Shared Quick Menu and dialog

M3b is complete for the agreed scope. The published candidate passed the host tests and native build, and the project owner accepted it on a Nintendo DSi XL Macro. The remaining hardware checks and deferred UX topics are recorded below.

## Behavior and integration

- **L+R+SELECT** opens Quick Menu from gameplay, keyboard or native menu input. Use Up and Down to move, **A** to select and **B** to resume. **Resume** and **Quit** work. Supported but unavailable actions are dimmed. GimliDS lists Save State, Load State, Reset and Emulator Menu in this state until M3c connects them. The library omits unsupported actions and checks availability before returning a selection.
- When quit confirmation is on, **B** in the dialog returns to Quick Menu with Quit still selected. With confirmation off, Quit goes straight to the existing checked shutdown. The held quit shortcut and native main-menu quit use the same libmacro dialog and storage checks. Write failures keep the emulator open.
- `libmacro/hotkeys.h` centralizes the common display, quit and Quick Menu bindings. GimliDS handles a fresh SELECT edge with both shoulders held before native dispatch. Extra physical keys veto the match, while touch may still be held. SELECT-first chords retain the native SELECT action, and L+R alone retains Turbo. If L+R is held before SELECT, Turbo can run until the complete chord is sampled. A pending two-second quit request takes precedence. [Conflict review for other emulators](../analysis/input.md#quick-menu-hotkey-candidate)
- `libmacro/menu.h` and `libmacro/src/menu.cpp` supply menu selection, capability filtering, release gating, confirmation and error presentation, and a small original glyph set. Native `Quit.cpp` owns pause restoration and dispatches Quit through the existing lifecycle. `Display.cpp` recognizes the chord before guest input dispatch and releases latched guest key input when entering the menu from emulation.
- `FrontendOverlay.cpp` draws an OBJ overlay without replacing native tiles or changing LCD routing. In Macro Mode it uses the engine already routed to the lower LCD. In dual-screen mode it uses the native sub-engine UI screen, including after LCD Swap. The adapter temporarily maps the native-unused VRAM E to main-engine OBJ or VRAM D to sub-engine OBJ, and restores bank mapping, sprite state, palette, display control and brightness. It preserves the native background layers. These are transient allocations on audited GimliDS banks. The library renderer has no SDK dependency. [Pinned libnds display and VRAM interfaces](https://github.com/devkitPro/libnds/blob/v1.8.3/include/nds/arm9/video.h)

## Host verification

Run from the project checkout with the matching GimliDS source beside it:

```bash
python3 tests/gimlids-m2b/run.py ../GimliDS --libmacro libmacro
```

Linux with GCC 14.2.0 and Python 3.13.5 passed **27 configuration cases**, **five Macro display shortcut sequences**, **nine lifecycle and overlay scenarios** and **four shared menu and dialog scenarios**. The lifecycle suite uses the production overlay adapter with simulated hardware registers and checks the chosen engine, OAM and bank setup, and restoration of display state. The menu suite covers chord matching, capability filtering, unavailable actions, resume and cancel, and the standalone title glyphs. The original 17 configuration cases also passed. The archived M3a source pair passed the legacy suites with the updated runner.

## Native build and provenance

[Download GimliDS-M3b-quick-menu.nds](https://github.com/sknauth/GimliDS/raw/29f183a36fccb18a0caac4ed4c1c28ee7f8b41de/GimliDS-M3b-quick-menu.nds). The binary is on GimliDS `test-builds/m3b` at `29f183a36fccb18a0caac4ed4c1c28ee7f8b41de`.

| Input | Exact revision |
| --- | --- |
| GimliDS `m3b/quick-menu` | [`7727c3417644d996ae00cbb41c22bb922e0e13d9`](https://github.com/sknauth/GimliDS/commit/7727c3417644d996ae00cbb41c22bb922e0e13d9) |
| ndsi-macro `main`, libmacro and host tests | [`8bd87ee9ee58d6f5f155b0757de293a49b1bcc04`](https://github.com/sknauth/ndsi-macro/commit/8bd87ee9ee58d6f5f155b0757de293a49b1bcc04) |

- NDS SHA-256 `9730627772d750b961de5096bc9c02107724ed5c5fc6a8c6cd2fed2404cc77d0`.
- Clean sequential build with the [M3a pinned Docker command](gimlids-m3a.md#native-build) from isolated source copies. It used devkitARM r65-1 with GCC 14.2.0, libnds 1.8.3-1, libfat-nds 1.1.5-1, Maxmod 1.0.15-1 and ndstool 2.3.1-1. The build issued the LTO wrapper's serial compilation notice.
- The 29,540-byte ARM7 payload is identical to M3a. ARM9 grew from 852,372 to 854,700 bytes. ARM9 ITCM is 31,376 bytes.

## Hardware acceptance

The project owner reported successful hardware acceptance of the published `GimliDS-M3b-quick-menu.nds` on a Nintendo DSi XL Macro. The result was reported for the run as a whole. Individual test IDs and a check count were not reported.

The project owner perceived no negative performance impact during the run. This was a subjective observation. Benchmark measurements were outside the reported run.

### Remaining hardware validation

- Validate Quick Menu and dialog behavior on intact dual-screen hardware, including both native LCD Swap positions.
- Deliberately induce a storage write failure on disposable media. Verify that the error is displayed and that the emulator can resume. See `HWR-CAP-09`, the write-error variant of `HWR-CAP-13`, and `HWR-GIM-12` where applicable.

### Repeat-run scope

Verify the NDS checksum and record the hardware and configuration in this report. Use [the Hardware Regression Suite](../testing/hardware-regression.md). Start with `HWR-CAP-10` through `HWR-CAP-13` and `HWR-GIM-13`. Recheck `HWR-GIM-02` and `HWR-GIM-03` for adjacent display and touch behavior, `HWR-CAP-06` through `HWR-CAP-09` for the existing quit paths, and `HWR-GEN-04` for launcher return. Compare affected input, pause and rendering paths with M3a on DSi XL Macro and intact dual-screen hardware. Retain the [earlier outstanding checks](gimlids-m3a.md#hardware-acceptance) separately.

## UX topics deferred to M4

- Add selectable global color themes, with the current blue palette as the starting default.
- Evaluate the visual transition from Quick Menu to the smaller quit confirmation dialog. The design decision remains open.
