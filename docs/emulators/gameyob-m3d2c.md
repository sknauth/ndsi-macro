# M3d.2c — GameYob Unified Quit and snapshots

The local combined candidate is ready for hardware testing. It builds on the [accepted M3d.2b Macro and Quick Menu candidate](gameyob-m3d2b.md). Hardware acceptance and final joint review for M3d.2c are pending.

## Native action review and implementation

- **Quit.** In the v0.5-hotfix baseline, native Quit to Launcher calls the SDK’s `exit(0)`. ROM → Exit saves SRAM when native autosave is off and the cartridge has battery RAM, then opens the native chooser after unloading the ROM. The shared Quit request uses libmacro’s hold, confirmation and cancel policy and ends at the same SDK handoff. Quick Menu, the native Quit to Launcher option and a two-second L+R+Down+B hold all use it. ARM9 samples the physical shortcut once per VBlank and services it in the foreground. The native menu, its paused loop and the ROM chooser can service the request. An active modal suspends shortcut sampling. The full chord is filtered from native dispatch. `confirm_quit` comes from the global preferences and defaults to off.
- **Quit persistence.** Accepted Quit drains dirty SRAM through native autosave when enabled and uses the native full SRAM save when autosave is off, matching the native ROM Exit save choice. The manual path is a change from the hotfix’s bare launcher exit. Chooser and GBS exits skip SRAM writes. Native autosave returns no status, and the hotfix’s `saveGame()` currently always returns zero. The adapter can propagate a nonzero manual result if the native implementation supplies one. Hardware readback is required to establish persistence.
- **Snapshots.** Native GameYob derives `.ys0`–`.ys9` from the ROM basename and uses `.yss` for suspend. The shared menu reads the current native slot, queries native availability before offering Load, and checks again immediately before loading. A shared save refreshes the native Load and Delete entries for that slot. The native version-5 writer and compatible reader still handle the same layout, names and ROM-relative paths. Save checks open, stream and close status. Load checks open and the version header and reports native rejection. The native payload reader still applies the state in place and has limited short-read handling. A matching version header alone cannot establish payload integrity. Failed overwrites may leave a partial snapshot because native saves write directly to the target.
- **SRAM and display ownership.** Native numbered Load restores snapshot SRAM in memory and synchronizes it to the battery file only with autosave enabled. Snapshot Save serializes SRAM into the state without separately saving the battery file. The adapter releases the sprite overlay before native snapshot I/O. It holds the scaled capture route quiescent and suspends native scanline drawing while Load refreshes tiles. It restores native video before refreshing sound during gameplay resume, since native channel updates can replace the temporary mute. It restores prior mute ownership and keeps native Sound Off. The native sound FIFO remains asynchronous.
- **Scope.** Quick Menu shows Resume, Save State, Load State and Quit. Slot selection stays in the native menu. Reset and Emulator Menu remain assigned to M3d.2d. ROM → Exit, Exit without saving, and Suspend continue through the native chooser.

## Local candidate and reproducible build

| Item | Exact value |
| --- | --- |
| GameYob base | `db184e99ac92e389e875aec2d42b4b82c1da855b` |
| Quit commit | `ce5e8fe7cf037aeb7037a322f4b99f789ccaf693` |
| Snapshot commit and combined revision | `a1fa204a267b40d642128864cdbdc0fcb6643db6` on local `m3d2c/quit-and-snapshots` |
| libmacro | `45105382adf042b40b200536a418dc05fccab599`, tree `091b31965bc3e7372a55619f314ab58927196ad4` |
| Artifact | `/home/skna/devel/ndsi-workspace/GameYob-M3d2c-quit-and-snapshots.nds`, 421,376 B |
| SHA-256 | `d3d814b310491bedd0bfaffd5b27ffdf761d9af47fdc91819fd0d2e2762e697f` |
| Build image | `devkitpro/devkitarm@sha256:a998edf6b06416b5c053edbcd879abfa22b1b88e9cd3f267f5c4ee9fec71a93a` |
| SDK | devkitARM r65-1 with GCC 14.2.0, libnds 1.8.3-1, libfat-nds 1.1.5-1, devkitARM CRT 1.2.6-1 and rules 1.5.1-1, grit 0.9.2-1, ndstool 2.3.1-1 |
| Local build records | `/tmp/gameyob-m3d2c.m023bN/{release,repeat}.log` and corresponding ARM9/ARM7 ELFs, maps, sections, symbols and disassembly under `release` and `repeat`. Quit-only records are under `/tmp/gameyob-m3d2c.euCkwC/quit` and its sibling `quit.log`. |

Use clean detached, tag-free GameYob checkouts of the combined revision and point `libmacro_checkout` at the pinned checkout’s `libmacro/` directory. Run this command in each independent GameYob checkout.

```bash
docker run --rm --network none --user "$(id -u):$(id -g)" \
  -e HOME=/tmp -e SOURCE_DATE_EPOCH=1504544685 \
  -v "$gameyob_checkout:/src" -v "$libmacro_checkout:/libmacro:ro" -w /src \
  devkitpro/devkitarm@sha256:a998edf6b06416b5c053edbcd879abfa22b1b88e9cd3f267f5c4ee9fec71a93a \
  sh -ec '
    export PATH="$DEVKITARM/bin:/opt/devkitpro/tools/bin:$PATH"
    make -j1 gameyob_dsi.nds LIBMACRO_DIR=/libmacro \
      CC="arm-none-eabi-gcc -Wno-error=implicit-function-declaration"
  '
sha256sum "$gameyob_checkout/gameyob_dsi.nds"
```

Two clean combined builds were byte-identical and each emitted the nine [inherited compiler warnings](gameyob.md#compiler-warning-assessment) and zero linker warnings. The independent Quit-only build also succeeded. Source commits and the candidate are local under the existing [EZ-Flash and NiFi redistribution restrictions](gameyob.md#redistribution-prerequisites-for-this-revision). The pinned libmacro source retains its MIT notice.

## Resource comparison

All quantities are bytes. Deltas compare the combined candidate with the accepted M3d.2b build on the same toolchain.

| Metric | M3d.2b | Quit only | Combined | Delta |
| --- | ---: | ---: | ---: | ---: |
| NDS file | 417,280 | 418,304 | 421,376 | +4,096 |
| ARM9 main payload | 331,948 | 333,276 | 336,084 | +4,136 |
| ARM7 main payload | 58,616 | 58,616 | 58,616 | 0 |
| ARM9i / ARM7i payload | 348 / 4,056 | 348 / 4,056 | 348 / 4,056 | 0 / 0 |
| ARM9 static main RAM extent | 671,508 | 672,844 | 675,652 | +4,144 |
| ARM9 main `.bss` | 362,272 | 362,280 | 362,280 | +8 |
| ARM9 linked gap to heap end | 2,998,508 | 2,997,172 | 2,994,364 | −4,144 |
| ARM9 ITCM used / capacity | 22,200 / 32,512 | 22,200 / 32,512 | 22,200 / 32,512 | 0 |
| ARM9 DTCM data including `.sbss` | 596 | 596 | 596 | 0 |
| ARM7 static IWRAM extent | 63,716 | 63,716 | 63,716 | 0 |
| ARM9 / ARM7 linked foreground stack gap | 15,020 / 33,820 | 15,020 / 33,820 | 15,020 / 33,820 | 0 / 0 |

ARM7 and ARM7i payloads are byte-identical to M3d.2b. ARM9i contents differ at the same size. The M3d.2b bank-E lease, capture handoff and two tile pages are reused. The GameYob gameplay call path uses 224 B of linked foreground frames through `RunSession`. The native Save and Load frames add 256 B and 272 B respectively, leaving 14,540 B and 14,524 B at entry to their deeper callees. The panel selection frame reserves 1,136 B and returns before either serializer is called. These counts exclude filesystem call depth, interrupt nesting and runtime stack high-water.

## Automated verification

- `python3 tests/gameyob-m3d2b/run.py ../GameYob-M3d2b --libmacro libmacro` passed 26 adapter cases and the native snapshot I/O case with host GCC 14.2. The same runner passed 11 cases against the M3d.2b base and 18 against the Quit-only commit. It exercises production input, overlay and shared policy code with stubbed DS services. The snapshot I/O case also runs the production serializer and loader against ordinary host files and `/dev/full`. It covers a numbered round trip, native suspend naming and consumption, both SRAM policies, open and write failures, and short or incompatible headers.
- `python3 tests/gimlids-m2a/run.py ../GimliDS --libmacro libmacro` and `python3 tests/gimlids-m2b/run.py ../GimliDS --libmacro libmacro` passed on GimliDS `88c4712ff29d072ac27c2176adad56119461dea4`. `python3 tests/stellads-m3d1a/run.py ../StellaDS --libmacro libmacro` passed 26 adapter cases and the native snapshot-path case on StellaDS `02f0e26abeec7683dc7db68b50e265187910027a`.

## Hardware checklist

Use the verified combined artifact, disposable saves and short ROM paths. Record device, launcher and version, preference values, and outcomes by test ID. Start with Nintendo DSi XL Macro. Use intact hardware separately for dual-screen and upper-backlight coverage.

| Tests | Focus | Status |
| --- | --- | --- |
| [HWR-GYB-07](../testing/hardware-regression.md#gameyob), HWR-GEN-04 | All three Quit entry points, confirmation and cancellation, short and full holds, chooser/launcher destinations, SRAM readback and relaunch | Pending |
| HWR-GYB-08, HWR-GYB-09 | Native-slot interoperability, both SRAM modes, detectable failures, audio timing and Sound Off | Pending |
| HWR-GYB-01 through HWR-GYB-06, HWR-GEN-02 and HWR-GEN-03 | GB/GBC chooser and direct launch, native menu, suspend, preference precedence, scaled and unscaled resume, lid, held input and matched pacing/audio | Pending |
| HWR-CAP-02 and intact variants of HWR-GYB-02, 04, 06, 07 and 08 | Both LCD routes, backlights, and native menu/chooser and modal restoration on intact hardware | Pending |
