# M3d.1c — Native Actions

This candidate builds on the [accepted M3d.1b Quit lifecycle](stellads-m3d1b.md). The project owner approved the native action scope. The original candidate failed Reset and Emulator Menu acceptance on Nintendo DSi XL Macro. The project owner accepted the corrected candidate on that hardware after both Beamrider retests and the remaining agreed checklist passed. M3d.1c remains open pending joint review. See the [regression investigation](stellads-m3d1c-regressions.md) for the device results and binary analysis.

## Implementation

- **Reset** asks for confirmation with the existing libmacro dialog. B returns to Reset in Quick Menu. A invokes the same Atari `Event::ConsoleReset` pulse, visual feedback and click as the native touch panel. This is the Atari console switch and leaves the cartridge loaded. A halted guest still follows the native halt and controller event rules.
- **Emulator Menu** hands off to the existing Atari control panel on the lower touch LCD. The adapter closes an active specialist subview using the native panel redraw, restores audio and leaves the native foreground in charge. The existing L+R+A display swap can return to the previous route after a handoff that switched screens. Native panel options, including the existing configuration icon, keep their original paths.
- **Save State and Load State** use the existing serializer and restore functions in `savestate.cpp`, with the same version `0x0004` byte layout. Native and Quick Menu actions use the same path. Quick Menu dims both actions while the existing SaveKey signal is busy. Load is available once the matching regular file exists. The adapter restores the overlay before calling the native operation with the foreground and TIA audio paused. The native halt state and other serialized fields follow the original restore semantics. The frontend rebases pacing on return.
- **ROM-relative paths** are captured when a ROM loads. A file such as `sd:/roms/Atari/My Game.A26` uses `sd:/roms/Atari/sav/my game.sav`. Volume and directory text are retained. The filename follows the native lowercase `.sav` convention. Relative launches resolve from the launch directory at load time. Browsing to another directory with the native chooser leaves the running ROM's state path intact. The implementation uses bounded filename and path construction, creates the adjacent `sav/` on save, and checks file open before the serializer writes. It leaves the working directory alone.

## Native limitations and deferrals

Hardware acceptance uses disposable storage, known-good ROMs and valid states made by the exact candidate for the same ROM. The native writer opens the final file directly, so a failed write can leave a partial or truncated state. It does not report individual write or close results. The native reader checks the version and restores fields directly into live state. Short reads and restored raw offsets are outside this milestone's validation, and a bad load can alter the guest. Same-version cross-build compatibility remains unverified. Only the existing native panel messages are in use. Extended error handling, new status or error dialogs, transactional storage, cross-build compatibility, dedicated SaveKey work and additional Cartridge Settings integration remain deferred. The busy flag is readiness, and SaveKey write results remain unverified. [SaveKey boundary](stellads-m3d1b.md#savekey-boundary-and-deferrals)

## Original candidate verification

The host suite ran 22 StellaDS adapter cases and the production snapshot path test. It exercises confirmed and canceled native Reset, panel handoff and display swap, save/load dispatch after overlay restoration, missing file and SaveKey busy availability, relative and volume-qualified paths, path bounds, and directory/file selection. The same-build hardware round trip was part of the later corrected candidate checklist. The full GimliDS/libmacro suite passed using the accepted GimliDS M3c revision `88c4712ff29d072ac27c2176adad56119461dea4`.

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

## Corrected candidate and resources

[Download `StellaDS-M3d1c2-native-actions.nds`](https://raw.githubusercontent.com/sknauth/StellaDS/87d2aaad68413e61d3d1c2718152bdaab36c64c6/StellaDS-M3d1c2-native-actions.nds). The workspace copy is retained beside the checkouts. The [corresponding-source record](https://github.com/sknauth/StellaDS/blob/87d2aaad68413e61d3d1c2718152bdaab36c64c6/M3d1c2-SOURCE.md) contains the build recipe, upstream and MIT notices, SDK sources and LGPL relinking instructions. The original build remains available above.

| Input | Exact value |
| --- | --- |
| StellaDS source | `02f0e26abeec7683dc7db68b50e265187910027a` on `m3d.1c/native-actions` |
| libmacro | `45105382adf042b40b200536a418dc05fccab599` |
| Regression tests | `b9e7ce1e0b71d7c545792f7af5cec7b23663eefd` on `ndsi-macro/main` |
| Publication | `87d2aaad68413e61d3d1c2718152bdaab36c64c6` on `test-builds/m3d1c-native-actions` |
| SHA-256 | `09d97e97628bb047f4a80f429292c3b464ac4319b738b004f9fa8dcdef1acc99` |
| Build | `make clean && make -j1 LIBMACRO_DIR=/libmacro` with `SOURCE_DATE_EPOCH=1797763423` and the same pinned image and SDK versions shown above |

The clean build produced no warnings. ARM7 is byte-identical to both earlier builds and retains the SHA-256 above. The ARM9 private data and code section measurements are from the linked ELF. Sizes are bytes.

| Metric | Corrected | Delta vs original M3d.1c | Delta vs accepted M3d.1b |
| --- | ---: | ---: | ---: |
| ARM9 payload | 1,228,604 | +64 | +1,456 |
| ARM7 payload | 24,852 | 0 | 0 |
| ARM9 ITCM, out of 32,512 | 31,392 | 0 | −224 |
| ARM9 DTCM, out of 16,384 | 12,992 | 0 | 0 |
| ARM9 `.bss` in main RAM | 1,459,936 | −64 | −648 |
| ARM9 static main RAM extent | 2,644,156 | 0 | +1,032 |
| Main RAM from `__end__` to `__eheap_end` | 1,025,860 | 0 | −1,032 |

### Corrected candidate verification

All 26 StellaDS adapter cases and the production snapshot-path test passed. The host checks exercise availability before the overlay lease, native calls after restoration, Reset and control panel return with audio ownership and held-input isolation, and the native screenshot trigger. The original M3d.1c source fails the new availability-order assertion. The GimliDS M2a and M2b/libmacro runners both passed on GimliDS `88c4712ff29d072ac27c2176adad56119461dea4` using the pinned libmacro revision.

```bash
python3 tests/stellads-m3d1a/run.py "$stella_source" --libmacro "$libmacro_dir"
python3 tests/gimlids-m2a/run.py "$gimli_source" --libmacro "$libmacro_dir"
python3 tests/gimlids-m2b/run.py "$gimli_source" --libmacro "$libmacro_dir"
```

From the candidate source directory in the pinned container, produce the disassembly and symbols from the linked ELF. Run the stack check on the host from the project checkout.

```bash
/opt/devkitpro/devkitARM/bin/arm-none-eabi-objdump -Cd arm9/StellaDS.elf > arm9.dis
/opt/devkitpro/devkitARM/bin/arm-none-eabi-nm -nC arm9/StellaDS.elf > arm9.sym
```

```bash
python3 tests/stellads-m3d1a/arm9-stack.py "$stella_source/arm9.dis" "$stella_source/arm9.sym"
```

The foreground stack is 2,624 bytes between `__sp_usr` and `__dtcm_end`. The check measures emitted stack adjustments, including compiler-generated clones, tail dispatch and the SDK's dynamic 24-byte FIFO message buffer. It covers reviewed DSi internal-SD cache-miss paths, including FAT cluster boundaries and dirty-page writeback. It is a static check of this pinned build and driver. Device stack measurements and flashcart DLDI driver bounds remain outside its scope.

| Reviewed path | Peak bytes | Headroom |
| --- | ---: | ---: |
| Availability, original SD cache-miss path | 1,560 | 1,064 |
| Availability, FAT cluster boundary | 1,608 | 1,016 |
| Save, check directory | 1,632 | 992 |
| Save, create directory | 2,520 | 104 |
| Save, open/create file | 2,568 | 56 |
| Save, write/extend and flush | 968 | 1,656 |
| Load, open existing file | 1,624 | 1,000 |
| Load, read | 704 | 1,920 |

## Hardware acceptance

The project owner reports that all agreed M3d.1c hardware tests passed on **Nintendo DSi XL in Macro Mode** with `StellaDS-M3d1c2-native-actions.nds`. The two corrected Beamrider checks passed first. The owner then completed the remaining checklist and reported a pass in aggregate. The report retains that granularity for the remainder.

### Initial Beamrider hardware gate

| Check | Corrected candidate result |
| --- | --- |
| `HWR-STL-05` | **Pass.** Beamrider Quick Menu Reset retest, covering cancellation, the native reset of the score, continued audio and normal fire input. |
| `HWR-STL-06` | **Pass.** Beamrider Atari control panel handoff and repeated L+R+A display swap retest, covering restored audio, responsive gameplay and the previous unsolicited `SNAPSHOT` and freeze symptoms. |

The initial failures remain recorded against the original published binary. [Original device results and binary investigation](stellads-m3d1c-regressions.md#device-observations)

### Hardware checklist

| Remaining checklist scope | Result |
| --- | --- |
| `HWR-STL-05` and `HWR-STL-06`, remaining agreed Macro checklist coverage | Included in the aggregate pass. The catalog retains comparison with native Reset and panel entry from an applicable specialist view. |
| `HWR-STL-07`, native and Quick Menu same-build snapshot round trip and TWiLight Menu++ direct-launch path | Included in the aggregate pass. The checklist uses valid states from this exact build and verifies the ROM-relative `sav/` directory. |
| `HWR-STL-02`, `HWR-STL-04`, `HWR-CAP-10` and `HWR-CAP-12`, agreed Macro regressions | Included in the aggregate pass. This covers the checklist for six-action navigation, Resume and Quit, input isolation, action availability and screenshot procedures. |

Intact dual-screen coverage, detailed PAL/NTSC timing and halt-preservation variants under `HWR-STL-03`, deliberately induced storage errors, and dedicated SaveKey persistence remain open. The native limitations and other deferrals above retain their scope. [Hardware regression catalog](../testing/hardware-regression.md) · [Earlier timing and display deferrals](stellads-m3d1a.md#remaining-validation) · [SaveKey deferrals](stellads-m3d1b.md#savekey-boundary-and-deferrals)

## Architecture and code review

The final review of the published source and linked ARM9 binary found no blocker for the accepted Macro scope. The 56-byte snapshot creation margin is a maintenance constraint for follow-up builds. The results below are submitted for joint review with the project owner.

| Area | Finding |
| --- | --- |
| Shared policy and native actions | libmacro supplies action selection, navigation, Reset confirmation and Quit policy. The StellaDS adapter owns dispatch, routing, input and audio. Reset reuses the native Atari console pulse. Emulator Menu exposes the existing touch panel and keeps the existing display swap. Snapshot format, ROM-relative paths and SaveKey readiness stay with StellaDS. |
| Display and resource ownership | The foreground waits for the existing scanline DMA and display capture before checking that VRAM E is in LCDC mode. Snapshot availability runs before the lease. The selector restores LCD routing, VRAM E, OAM, palette, display control and brightness before returning to native dispatch. The original screenshot code and ARM7 payload are unchanged. |
| Audio, input and timing | The foreground pause masks Timer 2 and quiets the TIA channel only when the timer IRQ was enabled on entry. On return it restores the TIA volume and re-enables the Timer 2 IRQ when it acquired the pause and Quit remains unaccepted. Modal release gating and a fresh physical-key sample suppress keys and touch held during display restoration. The main loop skips native controller mapping for the handled iteration and rebases native pacing. Quit still rechecks SaveKey at each request. |
| Snapshot boundary | The menu snapshots availability for one session. The overlay and native storage paths use separate non-inlined frames. The directory lookup helper also releases its `stat` buffer before `mkdir`. Save and Load use the unchanged native field sequence. Short I/O, durability and raw restore-offset limitations retain the native behavior described above. |

### Snapshot creation stack margin

The stack check rerun for this review measured **2,568 of 2,624 bytes** on the deepest reviewed linked path. This includes new-file creation through libfat directory entry scanning at a FAT cluster boundary, cache access and internal-SD FIFO handling. **56 bytes remain**, about **2.1%** of the foreground stack. Creating the `sav/` directory itself leaves 104 bytes. The device pass covers ordinary use of the accepted binary. The exact cache state, deepest call path and stack high-water mark on the device were unobserved.

This is a narrow positive margin for the reviewed path in the pinned binary. Extra live locals, instrumentation, inlining or a change to the SDK, filesystem backend or DTCM layout can consume it. A stack crossing can overwrite live DTCM data, including the TIA sample pointers identified in the original investigation. The static check covers reviewed call chains for the pinned internal-SD driver, with flashcart DLDI driver bounds outside its scope. Changes affecting these call chains or the memory layout should rerun the check on the new linked ELF and repeat the affected hardware checks on that candidate. A non-positive margin blocks that candidate until corrected. [Reproduction and measurements](#corrected-candidate-verification) · [Original stack overrun](stellads-m3d1c-regressions.md#confirmed-arm9-stack-budget-regression)
