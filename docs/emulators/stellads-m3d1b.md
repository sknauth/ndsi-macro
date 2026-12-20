# M3d.1b — Unified Quit Lifecycle

The project owner approved normal Quit through libmacro, using the existing SaveKey busy signal and native cleanup. The candidate builds on the [accepted M3d.1a correction](stellads-m3d1a.md#corrected-candidate). M3d.1b remains open pending hardware acceptance and joint review.

## Implementation

- **One normal Quit path.** Quit in the Quick Menu, the held shortcut and the startup and in-game power icons go through `libmacro::Quit`. The existing global `confirm_quit` preference controls the shared dialog in both display modes and defaults to off. The two native power-icon callers use the shared path in place of `dsWaitOnQuit()`. Cancellation from the Quick Menu keeps Quit selected. Other cancellations return to the invoking view. Menu and modal input are gated through release.
- **Display-timed shortcut.** The existing ARM9 VCOUNT handler samples L+R+Down+B once per display interval. The shared policy requests Quit after 120 complete intervals, approximately two seconds at the DS display cadence. PAL, NTSC and full-speed guest frame counts are independent of this clock. The IRQ latches a request and the startup panel or gameplay foreground services it. The complete chord is filtered from native controls. A partial hold or lid closure resets timing. Blocking native choosers, options, state and high-score screens retain ownership of input. The sampler is suspended there and while shared modals run. On return, it discards a pending hold and requires an already-held chord to be interrupted before rearming.
- **Native exit and restoration.** Foreground dispatch pauses the existing TIA audio path when active and leases the current main-engine overlay for dialogs. Cancel or busy restores the display and any audio pause acquired by the adapter. An accepted request reaches `STELLADS_QUITSTDS` and skips further guest dispatch. Existing `dsFreeEmu()` stops Timer 2 and deletes the console before the normal ARM9 return. The ARM7 emergency path and the emulation core retain their existing code.

## SaveKey boundary and deferrals

The Quit callback queries the native `gSaveKeyEEprom->IsBusy()` when SaveKey is attached. Busy covers the active I²C state and dirty flags. A busy Quit shows `SAVEKEY BUSY` and allows Resume and retry. A previously active transaction may need guest progress before it can settle. The adapter leaves periodic writes and cleanup with StellaDS.

Native `WriteEEtoFile()` returns `void`, ignores write and close results, and clears dirty flags and sets the “SAVEKEY WRITTEN” message even when file open fails. An idle reading is therefore readiness according to native state. It cannot establish that writes succeeded or that data is durable. Dedicated SaveKey write-status changes and persistence tests, transactional storage, emulator-specific bug fixes and M3d.1c native actions remain deferred. The accepted M3d.1a coverage and its open hardware variants retain their scope. [Native SaveKey behavior](stellads-integration.md#native-actions-and-persistence) · [M3d.1a deferrals](stellads-m3d1a.md#remaining-validation)

## Verification

The exact paired checkouts passed 15 StellaDS adapter cases and the full GimliDS/libmacro suite with Debian GCC 14.2.0. The GimliDS regression used `88c4712ff29d072ac27c2176adad56119461dea4`. In addition to the prior renderer and input checks, the suite exercises explicit confirmation off, cancel, busy and retry, confirmation canceled from Quick Menu, startup and gameplay hold timing, interruption and lid handling, overlapping hotkeys and shortcut rearming after native submenus. SaveKey behavior in those tests is a simulated busy status.

From the project checkout, use the libmacro source from the candidate revision:

```bash
python3 tests/stellads-m3d1a/run.py ../StellaDS --libmacro libmacro
python3 tests/gimlids-m2b/run.py ../GimliDS --libmacro libmacro
```

## Published candidate and resources

[Download `StellaDS-M3d1b-unified-quit.nds`](https://raw.githubusercontent.com/sknauth/StellaDS/a015d4bd85a0a906af8389cd79be946c592f05f8/StellaDS-M3d1b-unified-quit.nds). The workspace copy is beside the repository checkouts. The [corresponding-source record](https://github.com/sknauth/StellaDS/blob/a015d4bd85a0a906af8389cd79be946c592f05f8/M3d1b-SOURCE.md) contains the reproducible build command, exact SDK sources and LGPL relinking instructions. The publication includes the approved libmacro MIT license and all corresponding upstream notices from M3d.1a.

| Input | Exact value |
| --- | --- |
| StellaDS source | [`0c41492cef06e16684b6ebc81131e3cef4343ab0`](https://github.com/sknauth/StellaDS/tree/0c41492cef06e16684b6ebc81131e3cef4343ab0) on `m3d.1b/unified-quit` |
| libmacro and host tests | [`45105382adf042b40b200536a418dc05fccab599`](https://github.com/sknauth/ndsi-macro/tree/45105382adf042b40b200536a418dc05fccab599) on `main` |
| Publication commit | `a015d4bd85a0a906af8389cd79be946c592f05f8` on `test-builds/m3d1b-unified-quit` |
| SHA-256 | `97f649e4aea683946cb663c35183f5c316d397e942cac73c3e002b4d4d9938c2` |
| Build | `make clean && make -j1 LIBMACRO_DIR=/libmacro` with `SOURCE_DATE_EPOCH=1797755772` |
| Toolchain | devkitARM r65-1 with GCC 14.2.0, libnds 1.8.3-1, libfat-nds 1.1.5-1, dswifi 0.4.2-1, grit 0.9.2-1, ndstool 2.3.1-1 |
| Image | `devkitpro/devkitarm@sha256:a998edf6b06416b5c053edbcd879abfa22b1b88e9cd3f267f5c4ee9fec71a93a` |

The clean pinned build produced no warnings. ARM payload sizes are taken from the NDS headers. TCM and RAM values are from the ARM9 link maps. Sizes are bytes.

| Metric | Accepted M3d.1a | M3d.1b | Delta |
| --- | ---: | ---: | ---: |
| ARM9 payload | 1,225,204 | 1,227,148 | +1,944 |
| ARM7 payload | 24,852 | 24,852 | 0 |
| ARM9 ITCM, out of 32,512 | 31,472 | 31,616 | +144 |
| ARM9 DTCM, out of 16,384 | 12,992 | 12,992 | 0 |
| ARM9 `.bss` in main RAM | 1,462,384 | 1,460,584 | −1,800 |
| ARM9 static main RAM extent (`__end__ − 0x02000000`) | 2,643,124 | 2,643,124 | 0 |
| Main RAM from `__end__` to `__eheap_end` | 1,026,892 | 1,026,892 | 0 |

ARM7 is byte-identical to the accepted M3d.1a payload and hashes to `fe126447619672bd7f862832d40aa7d794975d409210894ff3f3f586b4153614`. ARM9 has 896 bytes of linked ITCM remaining.

## Hardware checklist

Use the exact published artifact on Nintendo DSi XL Macro. Record the launcher, configuration, selected variants and fixture. Hardware results are pending.

- **`HWR-STL-04`, `HWR-CAP-07`, `HWR-CAP-08`, `HWR-CAP-13`** — Try Quit in Quick Menu and both native power icons with confirmation unset, off and on. Confirm on separate runs. With confirmation on, cancel and retry, checking for a single dialog, preserved Quit selection, restored view and audio, and no repeated entry from a held stylus or buttons.
- **`HWR-CAP-06` and applicable `HWR-CAP-05` variants** — In the startup panel and gameplay, compare short, interrupted and approximately two-second holds. Retry in full-speed mode to check timing independence. Release the chord in parts and check for stray input. On a device and launch setup that supports lid sleep, close the lid during a partial hold and check that wake requires a fresh hold. During a ROM chooser or native options screen, check that the native screen keeps control and the prior hold cannot trigger on return.
- **`HWR-STL-01`, `HWR-STL-02`, `HWR-CAP-10`** — Check native LCD Swap and stylus isolation, then open Quick Menu from both Macro views. Navigate between Resume and Quit and confirm the highlight updates without flicker. Resume with A or B and verify the previous view, audio, input and before/after BMPs. This candidate provides the multi-action hardware fixture. The previously deferred multi-action result stays open until that test is reported.
- **`HWR-GEN-04`** — Verify native return and relaunch via TWiLight Menu++ after a normal Quit. Include direct ROM startup if available. Use expendable fixtures and allow storage activity to settle before normal Quit.

Intact dual-screen, detailed gameplay timing and halt-preservation, deliberately induced storage errors, and dedicated SaveKey persistence coverage retain their prior deferrals. The SaveKey busy path is covered by host tests and does not stand in for storage validation.
