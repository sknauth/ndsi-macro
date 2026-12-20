# M3d.2a — GameYob native baseline

The local candidate builds the audited [GameYob revision `45599fbb2f08b2f8042e7f9f47578ef078f2e889`](https://github.com/Stewmath/GameYob/tree/45599fbb2f08b2f8042e7f9f47578ef078f2e889), titled `CAMERA: Fixed settings menu`. The two independent clean builds match byte for byte. GameYob's tracked source, assets and Makefiles match that revision. The fork and upstream `master` both resolve to the audited revision. M3d.2a remains open pending hardware acceptance and joint review. Public binary distribution is pending the provenance checks below.

| Local candidate | Exact value |
| --- | --- |
| Artifact | `GameYob-M3d2a-baseline.nds`, in the workspace beside the checkouts |
| SHA-256 | `f3b5504a384b6b9e5fedc3cbe6d7d7cd49c5684394b2420df1db4eb65132911c` |
| Size | 474,112 bytes |
| NDS banner | `GameYob 4559` |
| Build image | `devkitpro/devkitarm@sha256:a998edf6b06416b5c053edbcd879abfa22b1b88e9cd3f267f5c4ee9fec71a93a` |
| SDK | devkitARM r65-1 with GCC 14.2.0, libnds 1.8.3-1, libfat-nds 1.1.5-1, devkitARM CRT 1.2.6-1 and rules 1.5.1-1, grit 0.9.2-1, ndstool 2.3.1-1 |
| Radio libraries | The revision's vendored `libdsnifi7.a` and `libdsnifi9.a` link into ARM7 and ARM9 respectively. The image's stock dswifi package is not substituted. |
| Hardware | Pending. The checklist below covers GB and GBC separately. |

## Pinned build and reproducibility

The existing pinned devkitARM image was tried first. The default `make -C platform/ds -j1` stops in ARM7 `sound.c` because `doCommand` and `startChannel` are called before declarations. GCC 14 treats this diagnostic as an error. The baseline uses a command-line `CC` override to retain that diagnostic as a warning. A source change or an older SDK is unnecessary for this build. The builds use the audited commit timestamp and a checkout without tags because the unchanged Makefiles call `git describe --always --abbrev=4` for the banner and version. [GCC 14 porting notes](https://gcc.gnu.org/gcc-14/porting_to.html#implicit-function-declaration)

From beside a local GameYob checkout, use a fresh directory for each run. A local clone preserves Git metadata for the native version string.

```bash
revision=45599fbb2f08b2f8042e7f9f47578ef078f2e889
build_root=$(mktemp -d)
git clone --no-local --no-tags --no-checkout GameYob "$build_root/source"
git -C "$build_root/source" checkout --detach "$revision"
docker run --rm --network none --user "$(id -u):$(id -g)" \
  -e HOME=/tmp -e SOURCE_DATE_EPOCH=1685141148 \
  -v "$build_root/source:/src" -w /src \
  devkitpro/devkitarm@sha256:a998edf6b06416b5c053edbcd879abfa22b1b88e9cd3f267f5c4ee9fec71a93a \
  sh -ec '
    export PATH="$DEVKITARM/bin:/opt/devkitpro/tools/bin:$PATH"
    make -C platform/ds -j1 CC="arm-none-eabi-gcc -Wno-error=implicit-function-declaration"
    for cpu in arm7 arm9; do
      base=platform/ds/$cpu/gameyob
      arm-none-eabi-objdump -h "$base.elf" > "$base.sections"
      arm-none-eabi-nm -nC "$base.elf" > "$base.sym"
      arm-none-eabi-objdump -Cd "$base.elf" > "$base.dis"
    done
  '
git -C "$build_root/source" diff --exit-code "$revision"
sha256sum "$build_root/source/platform/ds/gameyob.nds"
```

The two candidate runs used separate clean checkouts and network-disabled containers. `cmp` passed. Each build emitted 17 compiler warnings, including the two implicit declarations and two later conflicting-type warnings, the unused ARM7 label, a motion-sensor macro redefinition, and existing ARM9 warnings for formats, indentation, signed comparisons, bounded copies, the file chooser's array-parameter `sizeof`, and the deprecated `register` specifier. There were no linker warnings. The inherited NiFi error path with a missing `printf` argument is outside this baseline's hardware scope.

GameYob reads private libfat structures for DS SRAM handling. The checked-in and linked-release headers agree for the used `PARTITION`, cache and disk definitions and the `FILE_STRUCT` fields accessed by GameYob. Other declarations differ, including private file-operation signatures and the directory-entry filename buffer. This comparison is limited to the accessed structures. Cold reads, creating a new save and reloading it from the DSi SD card remain device checks. [Pinned libfat source](https://github.com/devkitPro/libfat/tree/fef8efe371e97b5b2281c6a8f6e4ba6c46f7dd12)

## Linked resource and stack budget

Payload sizes come from the NDS header. Resident section sizes, stack boundaries and linked addresses come from the ARM9 and ARM7 ELFs and maps. All sizes are bytes.

| Metric | ARM9 | ARM7 |
| --- | ---: | ---: |
| Main NDS payload | 386,068 | 61,424 |
| Additional DSi payload in NDS header | 348 | 4,056 |
| Main RAM static extent / ARM7 IWRAM static extent | 615,876 in main RAM | 66,524 in IWRAM |
| Additional resident DSi code and zero-initialized data | 348 | 4,388 |
| Main `.bss` | 259,472 | 5,556 |
| Main RAM between ARM9 `__end__` and linker `__eheap_end` | 3,054,140 | — |
| ITCM content / linker capacity | 29,144 / 32,512 | — |
| DTCM data including `.sbss` / capacity | 544 / 16,384 | — |
| Foreground stack gap to linked data | 15,072 | 31,012 |

The ARM9 gap is `0x02ff3d00 - 0x02ff0220` (`__sp_usr - __sbss_end`). Using `__dtcm_end` would omit the following 24-byte `.sbss`. The ARM7 gap is `0x0380fd00 - 0x038083dc` (`__sp_usr - __bss_end__`) in IWRAM. Both foreground gaps exclude the separate privileged-mode stack areas above them. These are linker limits before runtime allocations or calls. ITCM has 3,368 bytes of linked space remaining.

Representative ARM9 storage paths below use emitted stack adjustments, including compiler-generated frames, the SDK's 24-byte SDIO FIFO message copy and FAT-cluster-boundary cache misses. The chooser path excludes the `__dirnext` dispatcher frame because it restores SP before entering libfat. In the linked disassembly, the native save path goes through `updateMenu()`, `stateSaveFunc(int)`, `Gameboy::saveState(int)`, `file_open`, newlib, and libfat file creation. ARM7's linked `main`, VBlank handler and audio timer callback frames are 24, 8 and 8 bytes respectively.

| Reviewed ARM9 path | Accounted depth | Gap remaining |
| --- | ---: | ---: |
| Startup chooser directory iteration | 2,240 | 12,832 |
| Native Save State, create file and scan directory | 2,752 | 12,320 |
| Native Load State, open existing file | 1,968 | 13,104 |

These are static measurements of selected call paths for the pinned DSi internal-SD implementation. They provide no runtime high-water measurement for nested calls, IRQs, unrelated paths, flashcart DLDI drivers or different toolchains.

## Native frontend behavior

- **Default input.** D-pad, A/B and Start/Select map directly to Game Boy controls, X duplicates Start and Y duplicates Select. R opens the native menu, L holds fast-forward and touch also requests the menu. `Settings → Button Mapping` supports named profiles. ARM7 separately checks L+R+Start+Select, so that chord is outside the normal menu Quit path. [Input audit](../analysis/input.md#gameyob)
- **Native menu.** D-pad moves or changes a setting, A activates an action, B closes the menu and L/R switch categories. The default menu mapping can leave emulation running with Single Screen off. The configurable Menu/Pause mapping and native Single Screen entry pause it. `ROM → Exit` returns to the chooser and saves SRAM when autosave is off. `Quit to Launcher` runs native cleanup then `exit(0)`. Observe the actual destination in the selected launch environment. [Menu audit](../analysis/menus.md#4-gameyob)
- **Display.** `Game Screen` chooses Top or Bottom. `Single Screen` puts gameplay and the menu or chooser on the selected LCD and turns the opposite backlight off. Changing Single Screen from the open menu flips the Game Screen selection, so confirm the intended LCD in the menu afterward. The native `Scaling` choices are Off, Aspect and Full. `Scale Filter` is separate. Scaling sends the rendered image to the sub engine via the native capture and ARM7 DMA path. Menus and the chooser use the unscaled console route. Test the switch in both directions. [Display audit](../analysis/display.md#gameyob--45599fb)
- **Launch.** With no ROM argument, the NDS starts in its native file chooser. After initialization, a direct ROM argument is passed as `argv[1]` to `mgr_loadRom`. In TWiLight Menu++ v27.25.1 both shipped extension definitions use the direct handler and target `/_nds/TWiLightMenu/emulators/gameyob.nds`. For the device test, use disposable media and verify that both active definitions resolve to the candidate. [Launcher audit](../analysis/launcher-integration.md#twilight-menu-v27251-extension-based-launchers)
- **Persistence.** `/gameyobds.ini` holds native preferences and input profiles. GameYob strips the ROM's extension and preserves the supplied path when naming SRAM `.sav`, numbered snapshots `.ys0`–`.ys9` and suspend `.yss`. SRAM may include RTC data for the supported mappers. Use valid same-build snapshots and short ROM paths because the native file and snapshot naming code uses fixed buffers. On DS, autosave can write through the disk interface using private libfat structures. Loading a numbered state with autosave enabled can also write the restored SRAM back to the battery file. A successful round trip is separate from coverage for failed writes, RTC accuracy or cross-build formats. [Persistence audit](../analysis/persistent-data.md#gameyob--slots-suspend-sram-and-rtc)

## Redistribution review

GameYob has an MIT license from Drenn and contributors. The DS build includes the original MIT-covered source and assets, separately attributed upstream code and SDK components. Preserve the GameYob MIT notice, the modified ARM7 and Aptina notices, the public-domain camera source attribution, the libnds notice, libfat BSD notices, and the applicable CRT and toolchain runtime notices in any eventual publication. The SDL Blip_Buffer is outside the DS build. [GameYob license](https://github.com/Stewmath/GameYob/blob/45599fbb2f08b2f8042e7f9f47578ef078f2e889/LICENSE) · [libnds at the pinned revision](https://github.com/devkitPro/libnds/tree/04ff07cd2ac0f3f0c13adc7d54fd2c5b850341d8) · [Pinned CRT and runtime source record](stellads-m3d1c.md#published-candidate-and-resources)

Two linked inputs still lack verified terms for this candidate.

| Component | Evidence and remaining gap |
| --- | --- |
| EZ-Flash 3-in-1 code | `3in1.cpp` credits aladdin and EZFlash Group and cites `512triplecardsrc.rar`. `OpenNorWrite` and `ReadNorFlashID` are present in the linked ARM9 ELF. The historical download was unavailable. The related official Apache-licensed EZ3 repositories do not establish the terms for the complete 3-in-1 excerpt. A third-party 3-in-1 mirror contains matching routines, with a GPL-3.0 license at the repository root and no identified grant from the original rightsholder covering this excerpt. [GameYob import](https://github.com/Stewmath/GameYob/blob/45599fbb2f08b2f8042e7f9f47578ef078f2e889/platform/ds/arm9/source/3in1.cpp) · [Official EZ3 release](https://github.com/ez-flash/ez3pda) · [Third-party 3-in-1 mirror](https://github.com/Dartz150/EZFlash3in1) |
| Vendored `libdsnifi7.a` and `libdsnifi9.a` | Upstream introduced binary archives and last updated these inputs as a dswifi derivative in `c3991fb`. The dswifi base has a Stephen Stair MIT notice. The archives contain dswifi and sgIP object names. The exact modified sources and covering notices for the vendored versions remain unverified. The stock SDK dswifi license alone leaves the changes to these exact archives unverified. [Upstream archive update](https://github.com/Stewmath/GameYob/commit/c3991fb34746f9155bcf495f1d63c4a8e0c6371f) · [Upstream dswifi license](https://github.com/devkitPro/dswifi/blob/master/dswifi_license.txt) |

The NDS is retained locally on the shared workspace. A public binary and download URL require resolving the two provenance gaps. The build record is available for reproducing the exact local artifact from the existing upstream source.

## GB and GBC hardware checklist

Use cartridge dumps or redistributable fixtures with known gameplay and sound. Use battery-backed fixtures for SRAM and disposable DSi SD media with short paths and fresh, backed-up saves. Record the SHA-256, loader version and mode, configured extension targets, LCD route and BIOS setting. Intact hardware is required to observe both LCD routes and backlights. A device with only a usable lower LCD can cover the lower-screen native Single Screen variant.

| Checks | Baseline scope |
| --- | --- |
| `HWR-GEN-01`, `HWR-GYB-01` | Start the NDS without arguments. Select one GB and one color-capable GBC ROM. Direct-launch each extension from TWiLight Menu++ and verify the actual candidate, correct ROM and subsequent relaunch. |
| `HWR-GEN-02`, `HWR-GEN-03` | In each ROM verify D-pad, A/B, Start/Select, X/Y aliases, L fast-forward and native menu entry with R or touch. Change categories, return with B, and check fresh keys, sound and visible pacing. |
| `HWR-CAP-02`, `HWR-GYB-02` | Check both physical routes on intact hardware. For both ROMs, exercise native Single Screen on Bottom, Scaling Off/Aspect/Full and a filter toggle. Check menu and chooser transitions with scaling enabled for gameplay. |
| `HWR-GYB-03` | In each battery-backed ROM create and reload recognizable SRAM through a normal exit and relaunch. Test default autosave and the native Exit action with autosave off. Create and reload a numbered same-build state, then verify suspend/resume and the ROM-relative filenames from both launch paths. |
| `HWR-GEN-04` | Verify `ROM → Exit` returns to the chooser, `Quit to Launcher` reaches the documented loader destination, and the candidate can be relaunched. |

Camera, NiFi, local linking, special cartridge accessories, DLDI flashcart storage, malformed snapshots and storage-failure injection have separate validation needs. All GameYob hardware results are pending. [Hardware regression catalog](../testing/hardware-regression.md#gameyob)
