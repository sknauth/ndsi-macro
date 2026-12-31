# M3d.2a — GameYob native baseline

M3d.2a is complete for Nintendo DSi XL Macro. The project owner approved the final joint review and accepted [GameYob `ed655549c316af20cd2839eea64cee59534c54d5`](#v05-hotfix-r65-candidate) as the integration baseline. The unmodified source builds reproducibly with the pinned devkitARM r65 toolchain, and all agreed GB and GBC hardware checks passed, including SRAM persistence with and without autosave. Intact dual-screen validation and the redistribution prerequisites remain open.

A later [hardware comparison](gameyob-native-display-investigation.md#hardware-comparison-and-disposition) reproduced scrambled text on first native menu invocation and an occasional graphical line at ROM startup on unmodified `ed65554`. Both are pre-existing native display issues. Their correction is deferred; the report documents the console initialization finding separately from the unlocalized startup-line cause.

## Historical `45599fb` candidate

The audited [GameYob revision `45599fbb2f08b2f8042e7f9f47578ef078f2e889`](https://github.com/Stewmath/GameYob/tree/45599fbb2f08b2f8042e7f9f47578ef078f2e889), titled `CAMERA: Fixed settings menu`, built byte for byte in two independent clean checkouts. It failed native Quit and ROM replacement on the owner's Nintendo DSi XL Macro. The artifact and [diagnostic findings](gameyob-m3d2a-regressions.md) remain available. Native fixes and further fault diagnostics are deferred. The fork's upstream-only default branch keeps its existing policy. The working TWiLight Menu++ binary remains a hardware comparison reference with unresolved exact build provenance.

| Local candidate | Exact value |
| --- | --- |
| Artifact | `GameYob-M3d2a-baseline.nds`, in the workspace beside the checkouts |
| SHA-256 | `f3b5504a384b6b9e5fedc3cbe6d7d7cd49c5684394b2420df1db4eb65132911c` |
| Size | 474,112 bytes |
| NDS banner | `GameYob 4559` |
| Build image | `devkitpro/devkitarm@sha256:a998edf6b06416b5c053edbcd879abfa22b1b88e9cd3f267f5c4ee9fec71a93a` |
| SDK | devkitARM r65-1 with GCC 14.2.0, libnds 1.8.3-1, libfat-nds 1.1.5-1, devkitARM CRT 1.2.6-1 and rules 1.5.1-1, grit 0.9.2-1, ndstool 2.3.1-1 |
| Radio libraries | The revision's vendored `libdsnifi7.a` and `libdsnifi9.a` link into ARM7 and ARM9 respectively. The image's stock dswifi package is not substituted. |
| Hardware | Acceptance failed on Nintendo DSi XL Macro. [Owner-reported results](#hardware-result) |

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

Camera, NiFi, local linking, special cartridge accessories, DLDI flashcart storage, malformed snapshots and storage-failure injection have separate validation needs. [Hardware regression catalog](../testing/hardware-regression.md#gameyob)

## Hardware result

The project owner tested `GameYob-M3d2a-baseline.nds` on Nintendo DSi XL Macro. The two failures were absent with the owner's original GameYob binary.

| Checklist area | Owner-reported result |
| --- | --- |
| GB and GBC launch (`HWR-GEN-01`, launch coverage in `HWR-GYB-01`) | **Pass.** GB and GBC ROMs launched. |
| Native Quit to Launcher (exit coverage in `HWR-GEN-04`) | **Fail.** Black screen, unresponsive controls and continuously looping audio. The failure also occurred when launched through TWiLight Menu++. |
| Loading another ROM | **Fail.** Guru Meditation with a stack/register trace. The trace contents and exact fault instruction were unavailable for analysis. |
| Control mappings (`HWR-GEN-03` variant) | X and Y did not act as Start and Select aliases in the tested configuration. Y switched scaling. The active INI profile is unverified. |
| GB and GBC SRAM readback (`HWR-GYB-03` variants) | **Not run.** Both SRAM tests remain open. |
| Other applicable Macro checks | **Pass**, reported in aggregate. Intact dual-screen and other unexercised variants remain open. |

### r61 diagnostic follow-up

The original TWiLight Menu++ GameYob returned to the launcher with Tetris (World). The r61 diagnostic reproduced the r65 Quit hang. With Tetris Rosy Retrospection, the r61 build also reproduced the Guru Meditation after returning to the chooser and reloading the same ROM. The matching r61 ARM9 ELF identifies a `memcpy` store to `0x00001000` at PC `0x0203F104`. The recovered Thumb frames establish that libfat received `0x800` as the file-read destination before the failing copy. The originating application buffer is still under investigation. A separate local ARM9 Quit diagnostic records checkpoints to SD for retrieval after a freeze. The two SRAM checks remain unrun. [Trace and Quit diagnostic](gameyob-m3d2a-regressions.md)

The owner's instrumented Quit run with Tetris (World) recovered the SD log through `04 unload-enter` and displayed a Guru Meditation. The exact trace ELF identifies a VCOUNT renderer reading through the null guest pointer after teardown. Audio was already looping in the native menu before Quit. The additional SD logging can widen the interval in which the IRQ fires. The cause of the uninstrumented hang and the origin of the reload buffer remain unresolved for those historical builds. [Instrumented hardware result and deferred corrections](gameyob-m3d2a-regressions.md#quit-trace-hardware-result)

## TWiLight Menu++ reference provenance

The owner's working local `gameyob.nds` is Git blob `f863dd76f97ac754ee4b7cf6d4954b12ce0e54c6` and has SHA-256 `357d1dfaed138240f78076efce1bda11e5ac43926a8d773ac129b4e1632fc1ac`. On the history leading to v27.25.1 (`8d3a32ff0b5cb7e588b9d030ab6e88bc2412f1bc`), the first matching blob is RocketRobz's April 24, 2020 update. Its diff replaces only the NDS. The May 19 revert briefly restored the prior blob `8fcec4dd807a64a147318c23b031b5ead1fa50cc`, then a second revert restored the April bytes. The two v27.25.1 Virtual Console trees carry those same bytes. The old blob entered TWiLight in 2018 in a commit describing a v0.5.2 recompilation. Both its ARM9 and ARM7 payloads differ from the April binary, so that commit description cannot identify the working reference. [April update](https://github.com/DS-Homebrew/TWiLightMenu/commit/391b51e83d1aa9b319457e043e6e5e930e7c046a) · [May restoration](https://github.com/DS-Homebrew/TWiLightMenu/commit/5c9406e5884dc9db832b5cabb6bbc04193281604) · [2018 replacement](https://github.com/DS-Homebrew/TWiLightMenu/commit/c510222fa1631b262384bc5858689f5924d463d6) · [v27.25.1 re-addition](https://github.com/DS-Homebrew/TWiLightMenu/commit/0765a105d487e64d73871825d3121f693204c1a7)

| Evidence | Working TWiLight reference | Audited `45599fb` |
| --- | --- | --- |
| NDS packaging | DSi-capable header, game code `GYOB`, title ID `0003000447594f42` and a banner with an empty version suffix | DSi-capable header, game code `####` and banner `GameYob 4559` |
| ARM9 load address and main payload sizes | `0x02004000`, ARM9 344,192 B, ARM7 58,852 B | `0x02000000`, ARM9 386,068 B, ARM7 61,424 B |
| Key configuration strings | `Key Config`, `A+B+START+SELECT` and `/gameyobds.ini` | `Button Mapping` and `/gameyobds.ini`; the combined-button label is absent |
| Source candidate and build layout | The public `v0.5-hotfix` merge `ed655549c316af20cd2839eea64cee59534c54d5` contains the reference strings and its top-level Makefile has a `GYOB` DSi build target | Separate DS build under `platform/ds`; the frontend has shared menu/configuration code and includes GB Camera support |

The combined-button label and shorter key-config heading match two September 2017 changes merged in `ed65554`. Both TWiLight blobs contain those strings. The public 2017 hotfix merge is therefore a credible source candidate, but the strings cannot distinguish it from a later fork or private changes. Its stock Makefile emits a version suffix using `git describe`, whereas the reference banner has an empty suffix. The upstream v0.5.2 release binaries also differ from the reference. The hotfix and audited master descend from a common 2014 revision and have distinct DS frontend and build layouts. This comparison does not establish a source diff for the reference itself. [Hotfix merge](https://github.com/Stewmath/GameYob/commit/ed655549c316af20cd2839eea64cee59534c54d5) · [Hotfix Makefile](https://github.com/Stewmath/GameYob/blob/ed655549c316af20cd2839eea64cee59534c54d5/Makefile) · [Audited DS Makefile](https://github.com/Stewmath/GameYob/blob/45599fbb2f08b2f8042e7f9f47578ef078f2e889/platform/ds/Makefile)

The historical TWiLight Azure jobs built the launcher with a rolling devkitARM install or with r50 and a forked libnds. Both packaged an existing `7zfile` tree. The Makefile has no GameYob target. Those SDKs describe the launcher builds. An older upstream GameYob commit documents compatibility with devkitARM r46 and libnds 1.6.1, which supplies a historical lead but no build record for these bytes. RocketRobz said in October 2024 that he did not recall which source was used. His referral to the DS-Homebrew fork was for contributions. No inspected record identifies the exact GameYob source revision, compiler, libnds/libfat/CRT versions, dependency versions, flags, or command used for the April binary. [TWiLight Azure workflow](https://github.com/DS-Homebrew/TWiLightMenu/blob/391b51e83d1aa9b319457e043e6e5e930e7c046a/azure-pipelines.yml) · [TWiLight packaging Makefile](https://github.com/DS-Homebrew/TWiLightMenu/blob/391b51e83d1aa9b319457e043e6e5e930e7c046a/Makefile) · [GameYob SDK update](https://github.com/Stewmath/GameYob/commit/b2f45e9e4d9495493095b3c5241ce04cdb7a77c1) · [Maintainer discussion](https://gbatemp.net/threads/gameyob-a-gameboy-emulator-for-ds.343407/page-112)

### Provenance decision

Joint review approved evaluating the public `ed65554` hotfix merge as an independent source candidate. The original source and SDK for the April 2020 binary remain undetermined. The TWiLight artifact, the audited `45599fb` result, and both r61 diagnostics remain available. Libmacro integration and native defect work stay deferred.

## v0.5-hotfix r65 candidate

| Item | Exact value |
| --- | --- |
| Source | [Stewmath/GameYob `ed655549c316af20cd2839eea64cee59534c54d5`](https://github.com/Stewmath/GameYob/tree/ed655549c316af20cd2839eea64cee59534c54d5), September 4, 2017, merge of Jimmy-Z's `v0.5-hotfix` changes |
| Local artifact | `/home/skna/devel/ndsi-workspace/GameYob-M3d2a-hotfix-ed65554.nds` |
| SHA-256 | `3006d6ebcc052e5c0d21c3a1353af7715e9e75224cdeddd12ddabc98c43bb288` |
| NDS size and identity | 407,040 B, `GYOB`, unit code 3, banner `GameYob ed655` |
| Build image | `devkitpro/devkitarm@sha256:a998edf6b06416b5c053edbcd879abfa22b1b88e9cd3f267f5c4ee9fec71a93a` |
| SDK | devkitARM r65-1 with GCC 14.2.0, libnds 1.8.3-1, libfat-nds 1.1.5-1, devkitARM CRT 1.2.6-1 and rules 1.5.1-1, grit 0.9.2-1, ndstool 2.3.1-1 |
| Build records | Stock log, two successful logs and matching NDS/ELF pairs under `/tmp/gameyob-m3d2a-hotfix.A22NA9` |
| Acceptance | Project owner accepted Nintendo DSi XL Macro coverage and approved the final joint review. Third-party redistribution prerequisites remain open. |

### Compatibility and reproducibility

The stock `make -k -j1 gameyob_dsi.nds` linked ARM9. GCC 14 rejected the ARM7 implicit declarations of `doCommand` at `sound.c:53` and `startChannel` at `sound.c:96`. The existing GameYob command-line compiler option reduced only the implicit-declaration diagnostic to a warning. Two clean detached, tag-free checkouts built in separate network-disabled containers and produced byte-identical NDS files. Both builds emitted nine compiler warnings and zero linker warnings. The warnings comprise the two implicit declarations, two later conflicting declarations, an unused ARM7 label, three bounded-copy diagnostics and a chooser array-parameter `sizeof` warning. The declarations remain in the upstream source. The build neither validates ARM7 audio at runtime nor changes its implementation. Both trees matched the selected commit after building. [GCC 14 porting notes](https://gcc.gnu.org/gcc-14/porting_to.html#implicit-function-declaration)

Use the following recipe twice with independent checkout directories. The explicit upstream DSi target builds the NDS without invoking the CIA packaging tool.

```bash
revision=ed655549c316af20cd2839eea64cee59534c54d5
build_root=$(mktemp -d)
git clone --branch v0.5-hotfix --no-tags --no-checkout \
  https://github.com/Stewmath/GameYob.git "$build_root/source"
git -C "$build_root/source" checkout --detach "$revision"
docker run --rm --network none --user "$(id -u):$(id -g)" \
  -e HOME=/tmp -e SOURCE_DATE_EPOCH=1504544685 \
  -v "$build_root/source:/src" -w /src \
  devkitpro/devkitarm@sha256:a998edf6b06416b5c053edbcd879abfa22b1b88e9cd3f267f5c4ee9fec71a93a \
  sh -ec '
    export PATH="$DEVKITARM/bin:/opt/devkitpro/tools/bin:$PATH"
    make -j1 gameyob_dsi.nds \
      CC="arm-none-eabi-gcc -Wno-error=implicit-function-declaration"
  '
git -C "$build_root/source" diff --exit-code "$revision"
sha256sum "$build_root/source/gameyob_dsi.nds"
```

### Compiler warning assessment

| Warning site | Count | Assessment against the accepted build |
| --- | ---: | --- |
| ARM7 `sound.c:53,96,108,178` | 4 | Two calls precede their declarations, and the later `void startChannel(int)` and `void doCommand(u32)` definitions conflict with the compiler's implicit declarations. The linked ARM7 instructions pass one 32-bit argument in `r0` directly to each intended routine and discard any return value. This accounts for the tested binary's calling convention while the invalid declarations remain a portability and build-maintenance issue. |
| ARM7 `main.c:58` | 1 | `scaling_end` has no incoming branch. The VBlank handler reaches `Wifi_Update()` by ordinary fall-through. The warning has no control-flow effect in this build. |
| ARM9 `cheats.cpp:170` | 1 | The destination and copy bound are both 20 bytes. A generic full-width copy could omit the terminator. The native source for this call constructs a 15- or 16-byte ROM title and terminates it inside its buffer, so the current caller bounds this copy. |
| ARM9 `console.cpp:661` | 1 | A message at least 33 bytes long fills the destination without a terminator. The function then uses `strlen` and `%s`. The incompatible-state message already exceeds the bound, so the error path can read past the buffer. The successful same-build checks leave this native limitation open. |
| ARM9 `filechooser.cpp:213` | 1 | The array parameter decays to a pointer and its `sizeof` expression gives one entry on ARM9. Both current callers pass exactly one extra extension, `.gbs` or `.bmp`. Adding a second extension would silently omit it from the chooser filter. |
| ARM9 `inputhelper.cpp:136` | 1 | The input parser copies up to all 100 bytes before calling string functions. Its current config reader uses `fgets` with a 100-byte buffer, so a successfully read line is terminated before the copy. The parser relies on that caller contract. This assessment does not establish behavior on malformed configuration or failed reads. |

The pinned build produced all nine warnings in both clean runs and zero linker warnings. Hardware acceptance applies to the reported Macro checklist. The warning sites remain available for joint review and future scoped work. [ARM7 source](https://github.com/Stewmath/GameYob/blob/ed655549c316af20cd2839eea64cee59534c54d5/arm7/source/sound.c) · [ARM9 source](https://github.com/Stewmath/GameYob/tree/ed655549c316af20cd2839eea64cee59534c54d5/arm9/source)

### Linked resource metrics

Sizes are bytes. Deltas are relative to the retained r65 `45599fb` candidate above.

| Metric | ARM9 | ARM7 |
| --- | ---: | ---: |
| Main NDS payload | 321,828 (−64,240) | 58,616 (−2,808) |
| Additional DSi NDS payload | 348 (0) | 4,056 (0) |
| Static RAM extent | 612,236 main RAM (−3,640) | 63,716 IWRAM (−2,808) |
| Additional resident DSi code and zero-initialized data | 348 (0) | 4,388 (0) |
| Main `.bss` | 313,112 (+53,640) | 5,556 (0) |
| Main RAM between ARM9 `__end__` and linker `__eheap_end` | 3,057,780 (+3,640) | — |
| ITCM content / linker capacity | 22,192 / 32,512 (−6,952 used) | — |
| DTCM data including `.sbss` / capacity | 596 / 16,384 (+52 used) | — |
| Linked foreground stack gap | 15,020 (−52) | 33,820 (+2,808) |

ITCM has 10,320 B free. The ARM9 stack gap is `0x02ff3d00 - 0x02ff0254`; the ARM7 gap is `0x0380fd00 - 0x038078e4`. These are linked bounds, with no measured worst-case call depth or runtime high-water mark. The hotfix requests a 2 MiB ROM bank cache in DS mode and 8 MiB in DSi mode at startup. The static RAM figures exclude this allocation and the SDK's runtime heap selection. The reference TWiLight binary differs in both main payload sizes and ARM9 load address.

### Architecture compared with `45599fb`

- **Core and frontend.** The hotfix uses DS-specific global guest and cartridge state in a top-level ARM9/ARM7 project. `45599fb` puts guest and ROM lifetimes under `Gameboy`, `RomFile` and the shared manager beneath `platform/common`, with a DS frontend under `platform/ds`. The hotfix lacks the newer Pocket Camera source. Native Single Screen and display scaling still use the DS display route and ARM7 copy path. Test menu and chooser transitions even where the options look the same.
- **Quit and ROM replacement.** The hotfix's `Quit to Launcher` calls `exit(0)` directly. `45599fb` calls save and unload via `system_cleanup()` first. The hotfix ROM chooser still calls `unloadRom()`, which schedules `clearGFX` for VBlank, synchronizes pending autosave, closes the save and frees external RAM. `loadRom()` handles the ROM file separately. A successful launcher return therefore establishes a different lifecycle from a successful save or ROM replacement.
- **Input and startup.** The hotfix default profile gives X to Save and Y to Scale. Start and Select map directly, R or touch opens the menu, and L is fast-forward. `Key Config` offers the guest A+B+Start+Select assignment. Both revisions read `/gameyobds.ini`. The hotfix uses `argv[1]` to load a ROM without the chooser. The chooser also has its own BIOS discovery path. Verify direct launches with a fresh profile and equivalent BIOS settings.
- **Persistence.** The hotfix derives `.sav`, numbered `.ys0`–`.ys9` and suspend `.yss` names from the ROM path. Use same-build states. Hotfix autosave uses stdio writes followed by close/reopen, while manual save calls the private libfat cache flush. `45599fb` also uses internal libfat structures for direct disk autosave. The hotfix's private access in the linked ARM9 reads `devoptab_t.deviceData` at `+0x58` and `PARTITION.cache` at `+4`, matching the linked SDK implementation. It looks up the internal-SD device by the name `sd`. Disk readback remains a hardware check. [Hotfix source layout](https://github.com/Stewmath/GameYob/tree/ed655549c316af20cd2839eea64cee59534c54d5) · [Audited shared manager](https://github.com/Stewmath/GameYob/blob/45599fbb2f08b2f8042e7f9f47578ef078f2e889/platform/common/gbmanager.cpp)

### Redistribution prerequisites for this revision

- The exact checkout lacks a root `LICENSE` file. The GameYob maintainer later added the Drenn and contributors MIT notice on the same hotfix branch. Preserve that notice and the original source attributions in any eventual publication and record the grant separately from the unchanged build checkout. This evidence for GameYob's own code does not establish terms for imported code and binary libraries. [Later MIT notice on the hotfix branch](https://github.com/Stewmath/GameYob/blob/db090e10894cfe47f1bea291c05c49d2fe1d7b16/LICENSE)
- The hotfix links EZ-Flash 3-in-1 routines from the same `3in1.cpp` blob as `45599fb` (`ec58bde7bf26966658a3ed9fa810edafddc2c808`). The ARM9 ELF contains `OpenNorWrite` and `ReadNorFlashID`. The original EZ-Flash redistribution grant remains unresolved.
- The hotfix links the older `libdsnifi7.a` and `libdsnifi9.a` blobs `6f285d7902b2fbec5bb9768c0d1dcb0f1e211324` and `d4617402e41a9cd1ec738012aac7917737dc5839`. Both CPUs contain linked `Wifi_Init` code. These are different archives from `45599fb`. They trace to the 2013 binary import, so the exact corresponding source and permission notices must be verified for this pair. Preserve the ARM7 template, libnds, libfat and applicable CRT/runtime notices. The later camera components are absent from this build. [NiFi binary import](https://github.com/Stewmath/GameYob/commit/9553a25ac1c7d888df4d558a860dd6a69804d104)

The candidate remains local. The unresolved EZ-Flash and NiFi prerequisites still block project publication.

### Hotfix hardware acceptance

The owner reported successful hardware acceptance of `GameYob-M3d2a-hotfix-ed65554.nds` on Nintendo DSi XL Macro. The following results retain the granularity reported for the [hardware checklist](../testing/hardware-regression.md#gameyob).

| Check | Owner-reported result |
| --- | --- |
| Agreed GB and GBC Macro hardware checklist | **Pass**, reported in aggregate |
| SRAM persistence | **Pass** with autosave enabled and with autosave disabled |
| Native Quit to Launcher regression | **Pass** |
| Native ROM chooser reload regression | **Pass** |
| Menu audio | The previous looping audio was not observed |

The accepted SRAM result covers the exercised save and readback variants. Native Quit calls `exit(0)` directly and provides no additional flush of pending SRAM. Intact dual-screen variants remain open, including LCD routing and backlight coverage. The historical `45599fb` and r61 results apply to their own binaries.

### Final M3d.2a joint review

The project owner approved the final joint review of `ed655549c316af20cd2839eea64cee59534c54d5` and accepted `GameYob-M3d2a-hotfix-ed65554.nds` (SHA-256 `3006d6ebcc052e5c0d21c3a1353af7715e9e75224cdeddd12ddabc98c43bb288`) for the reported Macro scope. The pinned r65 build recipe, nine inherited warning assessments and native lifecycle and persistence limitations remain part of the accepted record. The earlier failed `45599fb` and r61 runs remain historical evidence.

Intact dual-screen validation, including LCD routing and backlights, is still outstanding. The build remains local pending verification of the exact EZ-Flash and NiFi redistribution prerequisites. Exact TWiLight build provenance remains unresolved. The [M3d.2b integration analysis](gameyob-integration.md) is prepared for separate joint review and scope approval before implementation.
