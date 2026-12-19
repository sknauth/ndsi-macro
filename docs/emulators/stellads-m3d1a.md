# M3d.1a — StellaDS Macro Mode and Resume Quick Menu

A local candidate is ready for hardware validation. M3d.1a remains open pending licensing approval for publication, hardware acceptance and joint review. The [accepted baseline](stellads.md) and its open intact dual-screen and dedicated SaveKey checks remain separate. The [integration analysis](stellads-integration.md#accepted-integration-stages) records the split between the display, checked Quit and native-action stages.

## Implementation

- `arm9/source/MacroFrontend.cpp` owns StellaDS hardware access. It reads libmacro preferences after FAT initialization and before the ROM-directory changes. Macro Mode uses the explicit global `macro_mode` setting or TWiLight Menu++ inheritance, then defaults to off. Macro routes the intro and game to main on the lower LCD, routes the startup panel and chooser to sub on the lower LCD, and turns off the upper backlight through libnds. Native rendering continues on both engines. In dual-screen mode the native initial route and swap handler still own the LCD assignment.
- Macro L+R+A handles the physical chord edge before controller mapping so the touch panel remains reachable even with controller modes that consume the shoulders. Hidden touch is stripped before native gameplay mapping. A touch held through a route change remains suppressed until lifted. Fresh touch on the visible Atari panel, keypad or paddle view follows the native path.
- The gameplay loop recognizes a fresh exact L+R+SELECT using the shared helper before mapping native keys. SELECT-first, standalone and partial chords retain native input. Only Resume is offered, with A or B returning. libmacro waits for release on entry and exit, and the adapter gates any fresh input that arrives during its VBlank restoration. Native menus, chooser and submenus retain ownership of their own loops.
- The synchronous menu leaves guest updates stopped at the foreground boundary and does not change `bHaltEmulation` or controller configuration. It masks Timer 2 and quiets the native ARM7 TIA channel only when the timer IRQ was enabled. It restores that audio state on return. The foreground loop rebases Timer 0, the display counter and the guest frame position after the modal wait, using the native Timer 0 stop/restart sequence for PAL. The native VCOUNT and VBlank handlers, TIA and ARM7 code are unchanged.
- The renderer requires the native LCDC mapping of VRAM E and waits for DMA 3 and display capture to go idle. The only other E consumer, screenshot generation, runs synchronously at a different point in the same gameplay loop. The lease backs up the 12 KiB it writes, then restores those bytes, E's LCDC mapping, main OAM, the six touched palette entries, display control and brightness. It uses six 4bpp main-engine sprites. In Macro it temporarily routes main to the lower LCD if the Atari panel was visible, then restores the previous route. The display stays on its current route in dual-screen mode. An unexpected E mapping skips the menu and suppresses the recognized chord. No other bank or DMA channel is allocated.
- The native power icon and native quit behavior remain in use. The settings reader also parses `confirm_quit` as part of its existing interface. StellaDS will use that value in M3d.1b. SaveKey and snapshot paths remain native. Existing `.sav` compatibility across builds with different memory layouts is outside this candidate's guarantee because some native states can contain raw offsets.

## Verification

The host tests compile the production adapter together with the pinned `menu.cpp` and `settings.cpp` and fake the DS register, FIFO, input and filesystem boundaries. They cover global preference precedence and inheritance, display and touch routing, a complete chord versus native partial chords, modal input release including a late press, A/B Resume, muted and active audio paths, DMA and capture exclusion, VRAM/OAM/palette/display restoration and a conflicting bank mapping. Physical display, sleep, guest timing, audio and storage behavior still require device verification.

From the `ndsi-macro` checkout, using the extracted library source specified below:

```bash
python3 tests/stellads-m3d1a/run.py ../StellaDS --libmacro "$build_root/library/libmacro"
python3 tests/gimlids-m2b/run.py ../GimliDS --libmacro "$build_root/library/libmacro"
```

All six StellaDS adapter checks and the GimliDS/libmacro suite passed with Debian GCC 14.2.0. The GimliDS run used the accepted M3c revision `88c4712ff29d072ac27c2176adad56119461dea4` and included the prior configuration, hotkey, dialog, quit and M3c action and snapshot checks.

## Local candidate and reproducibility

| Input | Exact value |
| --- | --- |
| StellaDS upstream base | `f8883d341727971e49e7ac4be88f5817d5b8236a` |
| StellaDS source | `9c4e6aca04cd37c1ca7cd427a44a2377a20cbd7b` on local `m3d.1a/quick-menu` |
| libmacro | `902c5ba4e3960b8e1eb369303311e69fb880a616`, the accepted GimliDS M3c pairing, with no libmacro source modifications |
| Local artifact | `StellaDS-M3d1a-quick-menu.nds` |
| SHA-256 | `f5ababbbcb4eb9f26fe03f1645af968a98a5e6f29df0df8ef8aa99eb4a56d000` |
| Docker image | `devkitpro/devkitarm@sha256:a998edf6b06416b5c053edbcd879abfa22b1b88e9cd3f267f5c4ee9fec71a93a` |
| Toolchain | devkitARM r65-1, GCC 14.2.0, libnds 1.8.3-1, libfat-nds 1.1.5-1, dswifi 0.4.2-1, grit 0.9.2-1, ndstool 2.3.1-1 |

From the project checkout with the sibling StellaDS checkout containing the candidate commit:

```bash
stella_revision=9c4e6aca04cd37c1ca7cd427a44a2377a20cbd7b
library_revision=902c5ba4e3960b8e1eb369303311e69fb880a616
build_root=$(mktemp -d)
mkdir "$build_root/source" "$build_root/library"
git -C ../StellaDS archive "$stella_revision" | tar -xf - -C "$build_root/source"
git archive "$library_revision" libmacro | tar -xf - -C "$build_root/library"
docker run --rm --network none \
  --user "$(id -u):$(id -g)" -e HOME=/tmp \
  -e "SOURCE_DATE_EPOCH=$(git -C ../StellaDS show -s --format=%ct "$stella_revision")" \
  -v "$build_root/source:/src" -v "$build_root/library/libmacro:/libmacro:ro" -w /src \
  devkitpro/devkitarm@sha256:a998edf6b06416b5c053edbcd879abfa22b1b88e9cd3f267f5c4ee9fec71a93a \
  sh -c 'make clean && make -j1 LIBMACRO_DIR=/libmacro'
cp "$build_root/source/StellaDS.nds" "$build_root/StellaDS-M3d1a-quick-menu.nds"
sha256sum "$build_root/StellaDS-M3d1a-quick-menu.nds"
```

The clean native build completed without warnings. The NDS header supplies payload sizes. The ARM9 map supplies TCM and RAM values, expressed in bytes.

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

Use the exact local artifact and record the hardware, storage, launcher, configuration, ROM fixtures and selected variants in this report. Compare with the accepted baseline under matched settings. Hardware results are pending.

- Cover `HWR-GEN-01`–`04` for native startup, menu round trips, controls and normal exit/relaunch. Include direct ROM startup if supported by the launch setup.
- Use `HWR-CAP-01`–`05` for Macro and intact dual-screen routing, preference precedence, applicable FAT volumes and sleep/wake. Use `HWR-CAP-10`–`12` for the Quick Menu only from gameplay, including with the native panel or specialist controller view displayed. The capability check expects only Resume.
- Use `HWR-STL-01`–`03` for panel access, held-touch filtering, the screenshot/overlay round trip, PAL/NTSC and full-speed pacing, audio and native halt. Keep dedicated SaveKey and shared-quit error checks for their separate scope.

## Licensing review for publication

StellaDS supplies the GPL version 2 text and describes the distribution as GPL 2.0 in its README. Its Stella `Copyright.txt` allows version 2 or later for the covered code. Keep the StellaDS port attribution and individual upstream notices. The GimliDS README also retains the original Frodo GPL version 2 or later notice. libmacro is independently developed in the project repository, which has no selected license. The existing SDK dependencies use zlib-style terms for libnds, MIT for dswifi and BSD-style redistribution terms in libfat headers. Preserve their notices and use the exact corresponding source and build instructions when preparing any distribution. [StellaDS README](https://github.com/sknauth/StellaDS/blob/f8883d3/README.md#L38-L47) · [Stella copyright notice](https://github.com/sknauth/StellaDS/blob/f8883d3/Copyright.txt) · [GimliDS licensing](https://github.com/sknauth/GimliDS/blob/88c4712/README.md#L174-L205) · [libnds notices](https://github.com/devkitPro/libnds/blob/master/libnds_license.txt)

| Option for the independent libmacro code | Effect |
| --- | --- |
| MIT (Expat) or BSD-2-Clause | Permissive option compatible with GPLv2 combinations, with broader reuse of libmacro itself. Carry the library copyright and license notices and comply with the applicable GPL terms for the combined emulator. MIT is the proposed option if the owner wants that flexibility. |
| GPL-2.0-or-later | Copyleft option with a GPLv2 route for compatibility with the current emulator targets. Use if the owner prefers copyleft for redistributed libmacro derivatives. |

Retain a GPLv2-compatible path for files governed by version 2 terms. GPLv3-only and Apache-2.0 do not provide that path. The project owner must approve the licensing choice and confirm rights to license the independently developed code. Before publishing, verify third-party asset and source notices and prepare corresponding source for the exact binary under the applicable terms. The local candidate, implementation and documentation commits have not been pushed. [GNU compatibility chart](https://www.gnu.org/licenses/quick-guide-gplv3.pdf#page=4) · [GPL version 2 text](https://www.gnu.org/licenses/old-licenses/gpl-2.0.html)
