# M3d.1c — Native Actions

This candidate builds on the [accepted M3d.1b Quit lifecycle](stellads-m3d1b.md). The project owner approved the native action scope. M3d.1c remains open pending hardware acceptance and joint review.

## Implementation

- **Reset** asks for confirmation with the existing libmacro dialog. B returns to Reset in Quick Menu. A invokes the same Atari `Event::ConsoleReset` pulse, visual feedback and click as the native touch panel. This is the Atari console switch and leaves the cartridge loaded. A halted guest still follows the native halt and controller event rules.
- **Emulator Menu** hands off to the existing Atari control panel on the lower touch LCD. The adapter closes an active specialist subview using the native panel redraw, restores audio and leaves the native foreground in charge. The existing L+R+A display swap can return to the previous route after a handoff that switched screens. Native panel options, including the existing configuration icon, keep their original paths.
- **Save State and Load State** use the existing serializer and restore functions in `savestate.cpp`, with the same version `0x0004` byte layout. Native and Quick Menu actions use the same path. Quick Menu dims both actions while the existing SaveKey signal is busy. Load is available once the matching regular file exists. The adapter restores the overlay before calling the native operation with the foreground and TIA audio paused. The native halt state and other serialized fields follow the original restore semantics. The frontend rebases pacing on return.
- **ROM-relative paths** are captured when a ROM loads. A file such as `sd:/roms/Atari/My Game.A26` uses `sd:/roms/Atari/sav/my game.sav`. Volume and directory text are retained. The filename follows the native lowercase `.sav` convention. Relative launches resolve from the launch directory at load time. Browsing to another directory with the native chooser leaves the running ROM's state path intact. The implementation uses bounded filename and path construction, creates the adjacent `sav/` on save, and checks file open before the serializer writes. It leaves the working directory alone.

## Native limitations and deferrals

Hardware acceptance uses disposable storage, known-good ROMs and valid states made by the exact candidate for the same ROM. The native writer opens the final file directly, so a failed write can leave a partial or truncated state. It does not report individual write or close results. The native reader checks the version and restores fields directly into live state. Short reads and restored raw offsets are outside this milestone's validation, and a bad load can alter the guest. Same-version cross-build compatibility remains unverified. Only the existing native panel messages are in use. Extended error handling, new status or error dialogs, transactional storage, cross-build compatibility, dedicated SaveKey work and additional Cartridge Settings integration remain deferred. The busy flag is readiness, and SaveKey write results remain unverified. [SaveKey boundary](stellads-m3d1b.md#savekey-boundary-and-deferrals)

## Verification

The host suite ran 22 StellaDS adapter cases and the production snapshot path test. It exercises confirmed and canceled native Reset, panel handoff and display swap, save/load dispatch after overlay restoration, missing file and SaveKey busy availability, relative and volume-qualified paths, path bounds, and directory/file selection. Native serialization bytes and guest restore behavior are exercised by the proposed same-build hardware round trip. The full GimliDS/libmacro suite passed using the accepted GimliDS M3c revision `88c4712ff29d072ac27c2176adad56119461dea4`.

```bash
python3 tests/stellads-m3d1a/run.py ../StellaDS --libmacro libmacro
python3 tests/gimlids-m2b/run.py ../GimliDS --libmacro libmacro
```

## Published candidate and resources

[Download `StellaDS-M3d1c-native-actions.nds`](https://raw.githubusercontent.com/sknauth/StellaDS/e772dcd5521c9f163baf54af5ff64a5474ed9bee/StellaDS-M3d1c-native-actions.nds). The workspace copy is retained beside the checkouts. The [corresponding-source record](https://github.com/sknauth/StellaDS/blob/e772dcd5521c9f163baf54af5ff64a5474ed9bee/M3d1c-SOURCE.md) contains the reproducible build recipe, exact SDK sources and LGPL relinking instructions. The publication carries the MIT and upstream notices from M3d.1b.

| Input | Exact value |
| --- | --- |
| StellaDS source | [`89a993f55cebc3e66b3fd85a6e8b0b5c82759f73`](https://github.com/sknauth/StellaDS/tree/89a993f55cebc3e66b3fd85a6e8b0b5c82759f73) on `m3d.1c/native-actions` |
| libmacro | [`45105382adf042b40b200536a418dc05fccab599`](https://github.com/sknauth/ndsi-macro/tree/45105382adf042b40b200536a418dc05fccab599), the same revision as M3d.1b |
| Host tests | `a5f5a9567c55d99d8994ffcc60ef01598efb13f7` on `ndsi-macro/main` |
| Publication commit | `e772dcd5521c9f163baf54af5ff64a5474ed9bee` on `test-builds/m3d1c-native-actions` |
| SHA-256 | `42cea792ba2b8c0db6f0c8ccdd56311f13581aed426691b54a7aadc4ab4855c5` |
| Build | `make clean && make -j1 LIBMACRO_DIR=/libmacro` with `SOURCE_DATE_EPOCH=1797759973` |
| Toolchain | devkitARM r65-1 with GCC 14.2.0, libnds 1.8.3-1, libfat-nds 1.1.5-1, dswifi 0.4.2-1, grit 0.9.2-1, ndstool 2.3.1-1 |
| Image | `devkitpro/devkitarm@sha256:a998edf6b06416b5c053edbcd879abfa22b1b88e9cd3f267f5c4ee9fec71a93a` |

The clean pinned build produced no warnings. Payload sizes are from the NDS headers. TCM and RAM values are from the ARM9 link maps. Sizes are bytes.

| Metric | Accepted M3d.1b | M3d.1c | Delta |
| --- | ---: | ---: | ---: |
| ARM9 payload | 1,227,148 | 1,228,540 | +1,392 |
| ARM7 payload | 24,852 | 24,852 | 0 |
| ARM9 ITCM, out of 32,512 | 31,616 | 31,392 | −224 |
| ARM9 DTCM, out of 16,384 | 12,992 | 12,992 | 0 |
| ARM9 `.bss` in main RAM | 1,460,584 | 1,460,000 | −584 |
| ARM9 static main RAM extent (`__end__ − 0x02000000`) | 2,643,124 | 2,644,156 | +1,032 |
| Main RAM from `__end__` to `__eheap_end` | 1,026,892 | 1,025,860 | −1,032 |

ARM7 is byte-identical to M3d.1b and hashes to `fe126447619672bd7f862832d40aa7d794975d409210894ff3f3f586b4153614`. ARM9 has 1,120 bytes of linked ITCM remaining. A source comparison confirmed the same snapshot version and ordered `fread` and `fwrite` field operations, with ARM7 and the emulation core unchanged.

## Hardware checklist

Use the published artifact on Nintendo DSi XL Macro. Capture the launcher, ROM and matching snapshot fixture with the outcome. Hardware results are pending.

- **`HWR-STL-05`** — Cancel then confirm Reset on a game that responds visibly to the Atari Reset switch. Compare with Reset on the native panel or START.
- **`HWR-STL-06`** — Open Emulator Menu from gameplay and a specialist view, if the fixture supports one. Verify the Atari control panel is touchable, the invoking input must be released, and L+R+A returns to the gameplay LCD route.
- **`HWR-STL-07`** — Create and restore a recognizable same-build state with Quick Menu and the native panel in both directions. Check the `sav/` directory next to the ROM. Repeat with TWiLight Menu++ direct ROM launch, preferably with a mixed-case name containing a space and a ROM directory separate from the emulator directory.
- **`HWR-STL-02`, `HWR-STL-04`, `HWR-CAP-10`, `HWR-CAP-12`** — Check six-action navigation without flicker, Resume and Quit cancellation, and native exit and relaunch. Check held input and verify the existing overlay screenshot procedures still work.

Intact dual-screen, detailed gameplay timing and halt-preservation, deliberately induced storage errors, and dedicated SaveKey persistence remain open. M3d.2 is a separate stage.
