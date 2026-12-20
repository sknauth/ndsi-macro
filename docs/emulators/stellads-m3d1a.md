# M3d.1a — StellaDS Macro Mode and Resume Quick Menu

M3d.1a is complete for the accepted Nintendo DSi XL Macro scope. The project owner approved the architecture review and accepted the corrected `StellaDS-M3d1a2-quick-menu.nds` after all focused hardware checks passed. The [accepted baseline](stellads.md) and its open intact dual-screen and dedicated SaveKey checks remain separate. The project owner subsequently approved the revised [M3d.1b scope](stellads-m3d1b.md).

## Corrected candidate

[Download `StellaDS-M3d1a2-quick-menu.nds`](https://raw.githubusercontent.com/sknauth/StellaDS/a840b60bdcb9b9a31e039091c89951c3a91e7a8a/StellaDS-M3d1a2-quick-menu.nds). The workspace copy is beside the repository checkouts. The [corresponding-source record](https://github.com/sknauth/StellaDS/blob/a840b60bdcb9b9a31e039091c89951c3a91e7a8a/M3d1a2-SOURCE.md) contains the exact Docker build command and distribution notices.

| Input | Exact value |
| --- | --- |
| StellaDS source | [`38843795e68d6c8fdc3b9ea741baaf11dc18ff2c`](https://github.com/sknauth/StellaDS/tree/38843795e68d6c8fdc3b9ea741baaf11dc18ff2c) on `m3d.1a/quick-menu` |
| libmacro and host tests | [`6366bd0a675cb13fc91126edf98cce46a620e54d`](https://github.com/sknauth/ndsi-macro/tree/6366bd0a675cb13fc91126edf98cce46a620e54d) on `main` |
| Publication commit | `a840b60bdcb9b9a31e039091c89951c3a91e7a8a` on `test-builds/m3d1a-quick-menu` |
| SHA-256 | `c1871e36ce6f099317e95bb84df07807364918b93a4e48ac6091e984ed6c50ad` |
| Build | Same pinned image and package versions as the initial build, `make clean && make -j1 LIBMACRO_DIR=/libmacro`, `SOURCE_DATE_EPOCH=1797707058` |

libmacro presents on entry and when the selected row changes. It still waits for input release after an ignored key. StellaDS updates the inactive tile page in VRAM E and switches the six OAM tile references at VBlank while the current panel stays visible. Its lease backs up and restores the 24 KiB written across both pages. A failing host test on the initial adapter reproduced the LCD Swap touch race by applying touch during the VBlank wait. StellaDS now samples touch again immediately before swapping and suppresses a held press through release. [Review findings and test coverage](stellads-m3d1a-review.md)

All eight StellaDS adapter checks and the complete GimliDS/libmacro suite passed with Debian GCC 14.2.0. The GimliDS checkout was `88c4712ff29d072ac27c2176adad56119461dea4`. The suites used the commands recorded below with the corrected snapshot of `libmacro` and test runner from `6366bd0`. The renderer fixture verified sprite visibility and tile references at the simulated VBlank, both tile regions, and restoration of all VRAM E, OAM, palette and display registers. The shared harness exercised both single-action and multi-action menus, including release gating and disabled actions.

The clean pinned build produced no warnings. ARM payload sizes are read from the NDS headers. TCM and RAM values are from the ARM9 link maps. Sizes are bytes.

| Metric | Initial M3d.1a | Corrected candidate | Delta |
| --- | ---: | ---: | ---: |
| ARM9 payload | 1,225,140 | 1,225,204 | +64 |
| ARM7 payload | 24,852 | 24,852 | 0 |
| ARM9 ITCM, out of 32,512 | 31,472 | 31,472 | 0 |
| ARM9 DTCM, out of 16,384 | 12,992 | 12,992 | 0 |
| ARM9 `.bss` in main RAM | 1,450,160 | 1,462,384 | +12,224 |
| ARM9 static main RAM extent (`__end__ − 0x02000000`) | 2,630,836 | 2,643,124 | +12,288 |
| Main RAM from `__end__` to `__eheap_end` | 1,039,180 | 1,026,892 | −12,288 |

The ARM7 payload is byte-identical across the upstream baseline and both M3d.1a candidates. Its SHA-256 is `fe126447619672bd7f862832d40aa7d794975d409210894ff3f3f586b4153614`. The 12 KiB increase in the tile backup accounts for the higher static main RAM extent.

### Focused hardware regression

The project owner ran the focused checklist with the corrected artifact on Nintendo DSi XL Macro. **All focused checks passed.**

- `HWR-STL-02`, `HWR-CAP-10` and `HWR-CAP-12` — Open Quick Menu with L+R+SELECT from gameplay and with the native panel visible. Tap and hold Up and Down repeatedly. The Resume-only panel should stay visible without blinking. Try A and B on separate runs. Verify the previous view and basic gameplay and audio return. Hold a button or stylus through entry or exit, then verify fresh input works after release. Take screenshots with L+R+Y before and after the overlay and inspect both BMPs.
- `HWR-STL-01` and `HWR-CAP-11` — Exercise native SELECT and L+R+A. Try a held stylus and a stylus press timed near the swap into the Atari panel. Verify the newly visible control responds only after lifting and touching again, and the hidden panel stays inactive when returning to gameplay.

### Direct ROM launch via TWiLight Menu++

Direct ROM launch passed on the Nintendo DSi XL Macro with the corrected StellaDS binary installed in `/_nds/TWiLightMenu/emulators`. The initial attempt had a deployment error. Installing the corrected binary in that directory resolved the launch issue.

### Remaining validation

- Detailed PAL/NTSC and resume pacing, including full-speed timing where applicable, and preservation of the native halt state across the Quick Menu round trip remain deferred under `HWR-STL-03`.
- Intact dual-screen validation, including both LCD routes, and the dedicated baseline SaveKey persistence tests remain open.
- Multi-action rendering on physical hardware remains deferred until StellaDS exposes another action. The host fixture covers selection changes and continuous sprite visibility across page updates.

## Initial candidate implementation

- `arm9/source/MacroFrontend.cpp` owns StellaDS hardware access. It reads libmacro preferences after FAT initialization and before the ROM-directory changes. Macro Mode uses the explicit global `macro_mode` setting or TWiLight Menu++ inheritance, then defaults to off. Macro routes the intro and game to main on the lower LCD, routes the startup panel and chooser to sub on the lower LCD, and turns off the upper backlight through libnds. Native rendering continues on both engines. In dual-screen mode the native initial route and swap handler still own the LCD assignment.
- Macro L+R+A handles the physical chord edge before controller mapping so the touch panel remains reachable even with controller modes that consume the shoulders. Hidden touch is stripped before native gameplay mapping. A touch held through a route change remains suppressed until lifted. Fresh touch on the visible Atari panel, keypad or paddle view follows the native path.
- The gameplay loop recognizes a fresh exact L+R+SELECT using the shared helper before mapping native keys. SELECT-first, standalone and partial chords retain native input. Only Resume is offered, with A or B returning. libmacro waits for release on entry and exit, and the adapter gates any fresh input that arrives during its VBlank restoration. Native menus, chooser and submenus retain ownership of their own loops.
- The synchronous menu leaves guest updates stopped at the foreground boundary and does not change `bHaltEmulation` or controller configuration. It masks Timer 2 and quiets the native ARM7 TIA channel only when the timer IRQ was enabled. It restores that audio state on return. The foreground loop rebases Timer 0, the display counter and the guest frame position after the modal wait, using the native Timer 0 stop/restart sequence for PAL. The native VCOUNT and VBlank handlers, TIA and ARM7 code are unchanged.
- The renderer requires the native LCDC mapping of VRAM E and waits for DMA 3 and display capture to go idle. The only other E consumer, screenshot generation, runs synchronously at a different point in the same gameplay loop. The lease backs up the 12 KiB it writes, then restores those bytes, E's LCDC mapping, main OAM, the six touched palette entries, display control and brightness. It uses six 4bpp main-engine sprites. In Macro it temporarily routes main to the lower LCD if the Atari panel was visible, then restores the previous route. The display stays on its current route in dual-screen mode. An unexpected E mapping skips the menu and suppresses the recognized chord. No other bank or DMA channel is allocated.
- The initial candidate uses the native power icon and native Quit behavior. The [M3d.1b candidate](stellads-m3d1b.md) connects those normal Quit requests and consumes `confirm_quit`. SaveKey and snapshot paths remain native. Existing `.sav` compatibility across builds with different memory layouts is outside this candidate's guarantee because some native states can contain raw offsets.

## Initial candidate verification

The host tests compile the production adapter together with the pinned `menu.cpp` and `settings.cpp` and fake the DS register, FIFO, input and filesystem boundaries. They cover global preference precedence and inheritance, display and touch routing, a complete chord versus native partial chords, modal input release including a late press, A/B Resume, muted and active audio paths, DMA and capture exclusion, VRAM/OAM/palette/display restoration and a conflicting bank mapping. These host checks use simulated hardware. Reported device coverage and deferred variants are listed below.

Use the initial candidate’s project checkout at `205e7b2` for the runner and the extracted library source specified below:

```bash
python3 tests/stellads-m3d1a/run.py ../StellaDS --libmacro "$build_root/library/libmacro"
python3 tests/gimlids-m2b/run.py ../GimliDS --libmacro "$build_root/library/libmacro"
```

All six StellaDS adapter checks and the GimliDS/libmacro suite passed with Debian GCC 14.2.0. The GimliDS run used the accepted M3c revision `88c4712ff29d072ac27c2176adad56119461dea4` and included the prior configuration, hotkey, dialog, quit and M3c action and snapshot checks.

## Published candidate and reproducibility

[Download `StellaDS-M3d1a-quick-menu.nds`](https://raw.githubusercontent.com/sknauth/StellaDS/e6542894081e15e259ffc35bcb21b31da02495a3/StellaDS-M3d1a-quick-menu.nds). The local artifact remains beside the repository checkouts. The `test-builds/m3d1a-quick-menu` branch carries the binary, [corresponding-source instructions](https://github.com/sknauth/StellaDS/blob/e6542894081e15e259ffc35bcb21b31da02495a3/M3d1a-SOURCE.md), and distribution notices.

| Input | Exact value |
| --- | --- |
| StellaDS upstream base | `f8883d341727971e49e7ac4be88f5817d5b8236a` |
| StellaDS source | [`2c9cf6c2c7d9da4279385c766202f064c546be63`](https://github.com/sknauth/StellaDS/tree/2c9cf6c2c7d9da4279385c766202f064c546be63) on `m3d.1a/quick-menu` |
| libmacro | [`205e7b26c5da2690ea3abe55a9caf02422f7d8e9`](https://github.com/sknauth/ndsi-macro/tree/205e7b26c5da2690ea3abe55a9caf02422f7d8e9/libmacro) on `main`, the accepted M3c implementation with MIT notices |
| Publication commit | `e6542894081e15e259ffc35bcb21b31da02495a3` on `test-builds/m3d1a-quick-menu` |
| Local artifact | `StellaDS-M3d1a-quick-menu.nds` |
| SHA-256 | `f5ababbbcb4eb9f26fe03f1645af968a98a5e6f29df0df8ef8aa99eb4a56d000` |
| Docker image | `devkitpro/devkitarm@sha256:a998edf6b06416b5c053edbcd879abfa22b1b88e9cd3f267f5c4ee9fec71a93a` |
| Toolchain | devkitARM r65-1, GCC 14.2.0, libnds 1.8.3-1, libfat-nds 1.1.5-1, dswifi 0.4.2-1, grit 0.9.2-1, ndstool 2.3.1-1 |

From the project checkout with the sibling StellaDS checkout containing the candidate commit:

```bash
stella_revision=2c9cf6c2c7d9da4279385c766202f064c546be63
library_revision=205e7b26c5da2690ea3abe55a9caf02422f7d8e9
build_root=$(mktemp -d)
mkdir "$build_root/source" "$build_root/library"
git -C ../StellaDS archive "$stella_revision" | tar -xf - -C "$build_root/source"
git archive "$library_revision" libmacro | tar -xf - -C "$build_root/library"
docker run --rm --network none \
  --user "$(id -u):$(id -g)" -e HOME=/tmp \
  -e SOURCE_DATE_EPOCH=1797699937 \
  -v "$build_root/source:/src" -v "$build_root/library/libmacro:/libmacro:ro" -w /src \
  devkitpro/devkitarm@sha256:a998edf6b06416b5c053edbcd879abfa22b1b88e9cd3f267f5c4ee9fec71a93a \
  sh -c 'make clean && make -j1 LIBMACRO_DIR=/libmacro'
cp "$build_root/source/StellaDS.nds" "$build_root/StellaDS-M3d1a-quick-menu.nds"
sha256sum "$build_root/StellaDS-M3d1a-quick-menu.nds"
```

The clean rebuild from the publication source revisions completed without warnings and was byte-identical to the existing local artifact. `SOURCE_DATE_EPOCH` retains the original candidate’s embedded build date. The NDS header supplies payload sizes. The ARM9 map supplies TCM and RAM values, expressed in bytes.

| Metric | Baseline | M3d.1a | Delta |
| --- | ---: | ---: | ---: |
| ARM9 payload | 1,218,700 | 1,225,140 | +6,440 |
| ARM7 payload | 24,852 | 24,852 | 0 |
| ARM9 ITCM, out of 32,512 | 31,504 | 31,472 | −32 |
| ARM9 DTCM, out of 16,384 | 12,992 | 12,992 | 0 |
| ARM9 `.bss` in main RAM | 1,403,376 | 1,450,160 | +46,784 |
| ARM9 static main RAM extent (`__end__ − 0x02000000`) | 2,577,580 | 2,630,836 | +53,256 |
| Main RAM from `__end__` to `__eheap_end` | 1,092,436 | 1,039,180 | −53,256 |

The ARM7 payloads are byte-identical by direct comparison. Both hash to `fe126447619672bd7f862832d40aa7d794975d409210894ff3f3f586b4153614`. The adapter and libmacro are linked in standard ARM9 text. The overlay's tile backup occupies 12 KiB, and the shared indexed menu panel occupies 24 KiB of `.bss`. The RAM extent measures linked static use and the remaining address range before the heap limit. Runtime heap usage and performance still need device checks.

## Hardware checklist

Use the exact local artifact and record the hardware, storage, launcher, configuration, ROM fixtures and selected variants in this report. Compare with the accepted baseline under matched settings. The owner’s results are recorded below at the reported granularity.

- Cover `HWR-GEN-01`–`04` for native startup, menu round trips, controls and normal exit/relaunch. Include direct ROM startup if supported by the launch setup.
- Use `HWR-CAP-01`–`05` for Macro and intact dual-screen routing, preference precedence, applicable FAT volumes and sleep/wake. Use `HWR-CAP-10`–`12` for the Quick Menu only from gameplay, including with the native panel or specialist controller view displayed. The capability check expects only Resume.
- Use `HWR-STL-01`–`03` for panel access, held-touch filtering, the screenshot/overlay round trip, PAL/NTSC and full-speed pacing, audio and native halt. Keep dedicated SaveKey and shared-quit error checks for their separate scope.

## Hardware results

The project owner tested the published `StellaDS-M3d1a-quick-menu.nds` on Nintendo DSi XL Macro. All applicable and exercised checks passed at the reported aggregate granularity. The table lists the separately reported outcomes and open variants.

| Coverage | Owner report |
| --- | --- |
| `HWR-STL-02`, Macro | Pass, including verification of the BMP screenshots. |
| `HWR-STL-03`, native halted startup | Launching a ROM with Y in the native chooser verified the native halted startup. |
| Remaining `HWR-STL-03` variants | Deferred. Detailed PAL/NTSC and resume pacing checks, including full-speed timing where applicable, and preservation of an existing halt across the Quick Menu round trip remain open. Halt preservation requires a separate Quick Menu round trip. |
| Intact dual-screen | Previously deferred coverage remains open, including both LCD routes. Dedicated baseline SaveKey persistence remains open separately. |

The owner observed Quick Menu flicker during D-pad navigation. The [approved code review](stellads-m3d1a-review.md) records the cause in the shared draw loop and StellaDS presenter and the implemented correction.

## Licensing and source provenance

The project owner approved MIT (Expat), SPDX `MIT`, for libmacro. The [library license](../../libmacro/LICENSE) and per-file SPDX notices name Steffen Knauth. History shows the project-authored M3a settings, input and quit extraction in `e760a7b`, the M3b menu and its small embedded glyph table in `8bd87ee`, and the M3c dialog change in `902c5ba`. Comparing the licensed revision with the accepted M3c revision after stripping the SPDX headers shows identical source bodies. The source review found no imported emulator code or separate font assets in the libmacro tree.

The StellaDS source diff covers the adapter, ARM9 build inputs and the two native frontend entry points. Dated modification notices are included. The upstream GPL text, Stella and StellaDS credits, the Aaron Giles notice, native assets, ARM7 and the emulation core were verified against `f8883d3`. The combined binary is distributed under the applicable StellaDS GPL version 2 terms. The publication branch includes the original MIT notice for Marco Paland’s tiny `printf` and the LGPL version 2 terms for Ron Fries’s TIA Sound. It supplies the existing TIA Sound sources and the corresponding build command for relinking. It also includes the notices for libmacro and the linked SDK components. Its source manifest identifies exact upstream revisions, including the MPL 2.0 DS CRT source, and records the image digest and build steps. [StellaDS copyright](https://github.com/sknauth/StellaDS/blob/2c9cf6c2c7d9da4279385c766202f064c546be63/Copyright.txt) · [Publication notices and corresponding source](https://github.com/sknauth/StellaDS/blob/e6542894081e15e259ffc35bcb21b31da02495a3/M3d1a-SOURCE.md)
