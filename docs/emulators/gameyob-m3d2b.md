# M3d.2b — GameYob Macro Mode and Resume Quick Menu

The project owner accepted the local candidate on Nintendo DSi XL Macro. It builds on the accepted [GameYob v0.5-hotfix baseline](gameyob.md#final-m3d2a-joint-review) and uses the approved L-first `L+R+SELECT` chord and temporary unscaled Quick Menu. The project owner approved the final joint review and closed M3d.2b for the accepted Macro scope. Intact dual-screen routing and the upper-backlight check remain outstanding.

## Implementation

- **Preferences and routing.** Read the shared preferences after GameYob mounts storage. Macro Mode uses the lower LCD for the active view and keeps the upper backlight off. The existing display callbacks apply this policy to native unscaled gameplay, scaled gameplay, menus and the chooser. Native Game Screen, Single Screen, scaling, filter and input mappings retain their stored values. The native config file and TWiLight settings stay under their existing ownership. Outside Macro Mode the native screen-selection and backlight policy applies. The adapter filters touch while the Macro gameplay route is unsettled or hidden and holds that touch blocked until release.
- **Input.** The frontend samples the physical chord before native dispatch. After L is held, an R edge mapped to native menu waits for SELECT while the two shoulders stay held. Completion consumes the sample. Abandonment delivers the pending native R menu action once. R alone still opens the native menu immediately. SELECT-first input and an R bound to a different action retain their native behavior. A simultaneous complete chord also works. The ARM7 emergency key path is unchanged. The shared menu is available in eligible GB/GBC gameplay, with Resume as its only action. Native menus, chooser, GBS, wireless link and printer sessions retain their own input paths. On return the adapter gates held controls, clears stale guest buttons and held fast-forward, preserves toggle state, and finishes the native foreground frame.
- **Capture and deferred display callbacks.** Drain native display setup before acquiring E. In scaled play, wait for the existing ARM7 DMA completion marker. Stop scaling at the ARM9 line-235 VCOUNT handoff, after native bank reclamation, then wait for the last armed capture and any ARM9 DMA to finish. A bounded timeout or unexpected VRAM mapping declines the lease. Once the peer has stopped, a capture timeout restarts native scaling through its staged route. The modal presents through the main engine on the previously lit gameplay LCD. Resume restarts native scaling and preserves the scale and filter choices. Queued display callbacks check the current route and defer across lid closure; interrupted scaled setup restarts from its first stage.
- **Overlay, audio and sleep.** Lease only bank E. Quiesce native guest drawing, back up two 4-bpp tile pages into main RAM, and preserve OAM, affected palette entries, window and display controls, brightness and the LCD route. Flip tile references at VBlank, keeping visible sprites enabled between presentations. Release the lease before resuming the native display route. The ARM9 adapter owns only a temporary native mute it acquires; it preserves Sound Off and leaves ARM7 audio timing, the sound FIFO and native lid handling active. Modal work waits for the lid to reopen, and held wake buttons must be released before choosing Resume. The native mute commands are asynchronous and do not provide an independent hardware volume acknowledgement.

GameYob changes are confined to the ARM9 adapter, ARM9 build inputs and narrow frontend hooks in `main.cpp`, `console.cpp`, `gbgfx.cpp`, `inputhelper.cpp`, `gameboy.cpp` and `gbsnd.cpp`. The `gameboy.cpp` changes sit in input dispatch and native menu pause selection. Guest CPU and emulated timing, persistence code, native Quit, ARM7 and libmacro sources are unchanged. The [approved integration analysis](gameyob-integration.md) describes the resource ownership and trade-offs.

## Local candidate and build

| Item | Exact value |
| --- | --- |
| GameYob source | `db184e99ac92e389e875aec2d42b4b82c1da855b` on local `m3d2b/macro-quick-menu`, based on `ed655549c316af20cd2839eea64cee59534c54d5` |
| libmacro | `45105382adf042b40b200536a418dc05fccab599`, tree `091b31965bc3e7372a55619f314ab58927196ad4`. The mounted checkout at `92db2e00744e8135147cc8e329e9f51a632b5829` has that same tree. |
| Artifact | `/home/skna/devel/ndsi-workspace/GameYob-M3d2b-quick-menu.nds`, 417,280 B |
| SHA-256 | `4f517c9bf552e0f3f666304cf60361835b460e136617e47a11c14f8cdb572aa2` |
| Build image | `devkitpro/devkitarm@sha256:a998edf6b06416b5c053edbcd879abfa22b1b88e9cd3f267f5c4ee9fec71a93a` |
| SDK | devkitARM r65-1 with GCC 14.2.0, libnds 1.8.3-1, libfat-nds 1.1.5-1, devkitARM CRT 1.2.6-1 and rules 1.5.1-1, grit 0.9.2-1, ndstool 2.3.1-1 |
| Build records | `/tmp/gameyob-m3d2b.5wpJVr/release.log` and the matching ARM9/ARM7 ELFs, maps, sections, symbols and disassembly under `/tmp/gameyob-m3d2b.5wpJVr/release` |

Use a clean detached, tag-free copy of the exact candidate revision. This command uses the same implicit-declaration compatibility option and build epoch as the accepted hotfix baseline. `gameyob_dsi.nds` is the upstream DSi target.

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

Two independent clean pinned builds produced byte-identical NDS files. Each emitted the same nine [inherited warnings](gameyob.md#compiler-warning-assessment) and zero linker warnings. The local artifact and source branch are retained under the existing [EZ-Flash and NiFi redistribution restrictions](gameyob.md#redistribution-prerequisites-for-this-revision). The libmacro source tree carries its MIT notice. The renderer follows the project-authored StellaDS layout and flip technique. Publication terms for the complete GameYob binary remain unresolved.

## Resource comparison

All quantities are bytes. Deltas are relative to accepted `ed65554` built with the same r65 image.

| Metric | Baseline | M3d.2b | Delta |
| --- | ---: | ---: | ---: |
| NDS file | 407,040 | 417,280 | +10,240 |
| ARM9 main payload | 321,828 | 331,948 | +10,120 |
| ARM7 main payload | 58,616 | 58,616 | 0 |
| ARM9i / ARM7i payload | 348 / 4,056 | 348 / 4,056 | 0 / 0 |
| ARM9 static main RAM extent | 612,236 | 671,508 | +59,272 |
| ARM7 static IWRAM extent | 63,716 | 63,716 | 0 |
| ARM9 main `.bss` | 313,112 | 362,272 | +49,160 |
| ARM9 linked gap to heap end | 3,057,780 | 2,998,508 | −59,272 |
| ARM9 ITCM used / capacity | 22,192 / 32,512 | 22,200 / 32,512 | +8 used |
| ARM9 DTCM data including `.sbss` | 596 | 596 | 0 |
| ARM9 / ARM7 linked foreground stack gap | 15,020 / 33,820 | 15,020 / 33,820 | 0 / 0 |

The ARM7 and ARM7i payloads compare byte for byte with the accepted baseline. Their SHA-256 values are `85202a17764e613f153aa4a8f6a21663240a2aa1097e5de2d43020d4204c1405` and `f6958df326150a3e81ed7963873d9041b67b5b40974386ac0ebb3490571d845d`. The 24 KiB tile backup and libmacro's 24 KiB pixel buffer account for nearly all added `.bss`. ARM9 has 10,312 B of linked ITCM space remaining.

The linked presentation chain uses 24 B in `main`, 48 B in `runEmul` with its inlined LCD path, 72 B in `gameboyUpdateVBlank`, 32 B in `serviceQuickMenuInput`, 1,120 B in `RunMenu` including the inlined OAM backup, 88 B in `RunQuickMenu` and 48 B in `Present`. At that boundary the reviewed foreground frames use 1,432 B, leaving 13,588 B before IRQ frames or other calls. The scaled restoration path keeps the 1,120-byte `RunMenu` frame, goes through the native VBlank task queue and does no filesystem I/O. The linked frame count is for the reviewed path. Runtime high-water and internal allocator/IRQ nesting remain unmeasured.

## Automated verification

- `python3 tests/gameyob-m3d2b/run.py ../GameYob-M3d2b --libmacro libmacro` passed 11 cases with host GCC 14.2. The tests compile the production adapter and libmacro, plus the native input hook and deferred scaled display callbacks against stubbed DS boundaries. They cover preference precedence, chord ordering and replay, capture and peer timeouts, exclusive lease, buffered tile switches, resource restoration, audio ownership, held input and lid wake.
- `python3 tests/gimlids-m2a/run.py ../GimliDS --libmacro libmacro` and `python3 tests/gimlids-m2b/run.py ../GimliDS --libmacro libmacro` passed on GimliDS `88c4712ff29d072ac27c2176adad56119461dea4`, including the shared menu and GimliDS M3c action paths. `python3 tests/stellads-m3d1a/run.py ../StellaDS --libmacro libmacro` passed 26 adapter cases and the native snapshot-path case on StellaDS `02f0e26abeec7683dc7db68b50e265187910027a`.
- The host harness exercises the expected shared-marker and IRQ ordering. Physical capture/DMA timing, lid power transitions and both LCD routes require hardware acceptance.

## Hardware acceptance checklist

Use the exact hash above and disposable SD media. Use the same GB/GBC fixtures and launch settings as the accepted baseline. Report the exact device, loader, settings and cases exercised.

| Checks | Focus |
| --- | --- |
| [HWR-GYB-04](../testing/hardware-regression.md#gameyob) | Global override, TWiLight inheritance and fallback. Lower-LCD native boot, chooser, gameplay and menus. Check upper backlight on intact hardware and preserve native INI values. |
| HWR-GYB-05 | R alone, staged L-first chord, abandoned chord, SELECT-first and complete chord. Check custom mappings, Resume only, and held touch and buttons across return. |
| HWR-GYB-06 | Repeated Open/Resume with scaling Off, Aspect and Full. Verify temporary unscaled presentation, native scaled return, borders and delayed display callbacks. Try lid closure during the menu and transition, Sound Off and Sound Timing Fix on/off. |
| HWR-GYB-01, HWR-GYB-02, HWR-GYB-03 and baseline lifecycle guardrails | GB/GBC chooser and TWiLight direct launch, native menu, SRAM readback with and without autosave, native Quit and ROM reload. Use same-build snapshots where applicable. |

Start with Nintendo DSi XL Macro. Keep intact dual-screen routing and backlight variants open until exercised on intact hardware. The [M3d.2c candidate](gameyob-m3d2c.md) extends this baseline with Unified Quit, Save State and Load State.

## Hardware acceptance results

The project owner reported that all applicable agreed checks passed on Nintendo DSi XL Macro with `GameYob-M3d2b-quick-menu.nds`. The result is recorded in aggregate. The upper-backlight check was unrun because intact dual-screen hardware was unavailable. Intact dual-screen routing remains open.

The owner reported that the Quick Menu looked good over scaled and unscaled gameplay. The temporary transition was barely noticeable and visually acceptable. This is a subjective observation from the hardware run. The owner requested that the scaling and overlay strategy be retained.

## Final architecture and code review

The review matched the local NDS SHA-256 to the recorded candidate and inspected GameYob `db184e99ac92e389e875aec2d42b4b82c1da855b` against `ed655549c316af20cd2839eea64cee59534c54d5`. The libmacro tree matches the recorded library revision. The GameYob host suite passed all 11 cases again. The GimliDS/libmacro suite and StellaDS adapter and snapshot-path suite also passed on rerun.

| Area | Finding |
| --- | --- |
| Adapter boundary | The shared library provides preferences, the chord matcher and Resume menu. GameYob retains LCD, VRAM, input and audio ownership. Preferences are read after the native mount and apply to effective routing without changing stored native choices. Only ARM9 integration code and build inputs differ from the hotfix. ARM7 and ARM7i remain byte-identical. |
| Scaling and VRAM | The foreground drains queued display tasks, requests the scaled handoff through line-235 VCOUNT, and checks the peer marker before stopping capture. It also checks the hardware capture and DMA status before taking the E lease. The lease pauses native guest drawing, restores the affected tiles, OAM, palette and display state, then returns control to the native staged scaler. The panel tile-reference switch runs at VBlank. Bulk tile copies run with the relevant sprites disabled or in the inactive page. Retain the strategy exercised on hardware. |
| Input and lid | The input hook runs ahead of native dispatch. It consumes a completed shared chord, retains standalone R and replays one abandoned staged R request. The modal uses physical controls. Wake and return gating prevent held controls from being passed through to gameplay. Deferred display callbacks check lid and route state, and resume the scaled transition from its first stage when interrupted. |
| Audio and timing | The foreground session keeps the existing VBlank and FIFO services available. It restores only the temporary mute it acquired and preserves the native Sound Off setting. The ARM9 mute shadow reflects native commands and guest updates. It provides no independent acknowledgement of the ARM7 volume state. The reviewed linked presentation path retains 13,588 B before IRQ frames or other calls. Runtime stack high-water and internal allocator/IRQ nesting remain unmeasured. |

Two exceptional paths remain review limits. An unavailable E lease or a pre-entry handoff timeout returns to gameplay without presenting the menu. The native scaling restart queues its VBlank stages and waits for them with a bound. If that final wait expires, the queued callbacks remain responsible for finishing the route and the adapter does not report a separate completion error. The owner reported no such failure in the accepted Macro run. The hardware result does not establish those fault paths or intact dual-screen and upper-backlight behavior.

The project owner approved the final joint review and retained the accepted candidate and its display strategy for the reported Macro scope. The EZ-Flash and NiFi redistribution prerequisites remain open, and the candidate stays local.
