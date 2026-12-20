# M3d.2a — GameYob baseline regression investigation

The owner-reported [Nintendo DSi XL Macro run](gameyob.md#hardware-result) failed acceptance on native Quit to Launcher and ROM replacement. The reproduced build is `GameYob-M3d2a-baseline.nds` (`f3b5504a384b6b9e5fedc3cbe6d7d7cd49c5684394b2420df1db4eb65132911c`), built from `45599fbb2f08b2f8042e7f9f47578ef078f2e889` with devkitARM r65. The binary and all emulator sources are preserved. The r61 follow-up reproduced both failures. The fault PC and ROM-specific results below identify separate diagnostic paths for the crash and the Quit hang.

This report preserves the historical investigation, hardware results and proposals for the earlier builds. The project owner later accepted [v0.5-hotfix `ed65554`](gameyob.md#hotfix-hardware-acceptance) as the integration baseline for Nintendo DSi XL Macro. Further diagnostics and native fixes are deferred. The [milestone report](gameyob.md#final-m3d2a-joint-review) records the remaining joint review.

## Hardware diagnostic on Nintendo DSi XL Macro

| Build | Result |
| --- | --- |
| Original TWiLight Menu++ GameYob | **Pass** for Quit to Launcher with Tetris (World). |
| r65 baseline | **Fail** for native Quit and ROM replacement in the original run. |
| r61 / GCC 13.1 diagnostic | **Fail** for Quit to Launcher with Tetris (World), matching the r65 failure. **Fail** for Tetris Rosy Retrospection after using ROM → Exit to reach the chooser and selecting the same ROM again. |

The project owner confirmed the Guru screenshot came from the r61 diagnostic. Its SHA-256 is `7d8361c9a5221faedd1fdef5aa0ed10d8c6494ed12b6a67e475825e89b1c76dd`. The workspace artifact compared byte for byte with the NDS produced alongside the retained r61 ARM9 ELF. The historical toolchain did not remove either failure. This run adds no SRAM readback results.

## Quit trace hardware result

The project owner ran local `GameYob-M3d2a-r61-quit-trace.nds` (SHA-256 `e3270540e19171e8e9be8706846a39ae6e6ecbc39cb3403f9f669211fc654c5d`) on Nintendo DSi XL Macro with Tetris (World). Audio was already looping while the native menu was open, before selecting Quit to Launcher. Quit displayed a Guru Meditation rather than the black-screen hang seen with the uninstrumented binary. The SD checkpoint method worked on device.

```text
01 cleanup-enter
02 save-enter
03 save-return
04 unload-enter
```

The save routine returned. These checkpoints do not establish an SRAM write, and both dedicated SRAM checks remain unrun. The first missing record is `05 unload-return`. The fault evidence below shows why that missing record alone does not locate the abort inside the native unload.

The owner transcribed the following values from the device screen. The disassembly checks below validate the values that determine the fault address and call path.

```text
Exception: data abort
Fault PC: 020082D0  Address: 0000D8A1

r0:  00000040  r1:  070002E0  r2:  00000020  r3: 02069102
r4:  00000018  r5:  FFFFFF80  r6:  00000083  r7: 00000001
r8:  00000000  r9:  02069050  r10: 00000000  r11: 07000400
r12: 00000020  sp:  02FF36B0  lr:  0000D840  pc: 020082D8

02FF36B0: 30303246 38443238
02FF36B8: FFFFFFFF FFFFFFFF
02FF36C0: FFFFFFFF 02067544
02FF36C8: 0203F32C 00000063
02FF36D0: 020545D0 02FF3720
02FF36D8: 000000FE 0000000A
02FF36E0: 00000001 02009334
02FF36E8: 02FF3728 01007E30
02FF36F0: 20000092 0202F954
02FF36F8: 00000F64 01007E30
```

## Identity of the working binary

The workspace copy `gameyob.nds` matches the Git blob `f863dd76f97ac754ee4b7cf6d4954b12ce0e54c6` shipped in the TWiLight Menu++ v27.25.1 DSi/Flashcard and 3DS Full Virtual Console trees. Its SHA-256 is `357d1dfaed138240f78076efce1bda11e5ac43926a8d773ac129b4e1632fc1ac`. The match was checked with `git hash-object` on the local copy and both entries in the tagged tree. The packaging commit is `0765a105d487e64d73871825d3121f693204c1a7`. It establishes distribution identity. The exact GameYob source commit and SDK used to produce the payload remain unresolved. [TWiLight packaging commit](https://github.com/DS-Homebrew/TWiLightMenu/commit/0765a105d487e64d73871825d3121f693204c1a7)

| Evidence | Working TWiLight binary | M3d.2a baseline |
| --- | --- | --- |
| Size | 429,568 B | 474,112 B |
| Game code and title | `GYOB`, GameYob with an empty version field | `####`, GameYob 4559 |
| ARM9 load address and entry | `0x02004000`, `0x02004800` | `0x02000000`, `0x02000800` |
| ARM9 and ARM7 main payload | 344,192 B and 58,852 B | 386,068 B and 61,424 B |
| UI identifiers found in ARM9 | `Key Config`, `/gameyobds.ini` | `Button Mapping`, `GB Camera`, `/gameyobds.ini` |

Both NDS files in the official `v0.5.2` ZIP were compared. Their bytes and payloads differ from the working TWiLight binary, and both embed `v0.5.2`. The working binary shares some older UI text with that release. These clues narrow its lineage without establishing an exact source tree or compiler. The inspected DS-Homebrew fork's default revision uses BlocksDS, includes `GB Camera`, and uses `/_nds/gameyobds.ini`. Those source clues give no positive match to the packaged binary. [Official v0.5.2 release](https://github.com/Stewmath/GameYob/releases/tag/v0.5.2) · [DS-Homebrew fork at the inspected revision](https://github.com/DS-Homebrew/GameYob/tree/c4d8672806b4a1cff8012fd40de4acf69b0094c2)

## Native Quit to Launcher

- **ARM9 cleanup.** `returnToLauncherFunc()` calls `system_cleanup()`, which runs `mgr_save()`, then `mgr_exit()` and cartridge teardown. The callback then calls `exit(0)`. Cleanup can block or fail before the SDK receives control. The menu callback sends no game-audio mute, and the sound destructor frees the wave sample buffer without stopping the corresponding ARM7 channel. [Menu callbacks](https://github.com/Stewmath/GameYob/blob/45599fb/platform/common/menu.cpp#L106-L146) · [Sound ownership](https://github.com/Stewmath/GameYob/blob/45599fb/platform/ds/arm9/source/dssoundengine.cpp#L25-L48)
- **ARM7 audio and IPC.** Startup passes shared RAM via `FIFO_USER_03`. Audio commands use `FIFO_USER_01`, plus a shared-memory mailbox serviced by ARM7 Timer 1 in Sound Timing Fix mode. The ARM7 sound handler increments a receipt counter on entry. The protocol provides no shutdown acknowledgement. ARM7 programs repeating hardware channels, including a wave channel referencing ARM9-owned sample memory. Native mute reduces the four emulated channels' volume, leaves the separate background channel alone, and does not stop Timer 1 or clear queued updates. The normal Quit callback has no explicit ARM7 audio stop or acknowledgement before freeing storage. A looped sound is consistent with an incomplete teardown or handoff. It does not show whether ARM7 was still servicing interrupts. [ARM7 loop and FIFO setup](https://github.com/Stewmath/GameYob/blob/45599fb/platform/ds/arm7/source/main.c#L160-L205) · [ARM7 sound commands](https://github.com/Stewmath/GameYob/blob/45599fb/platform/ds/arm7/source/sound.c#L108-L246)
- **SDK handoff.** The r65 linked sequence is newlib `exit` → `_exit` → `__syscall_exit` → libnds `__libnds_exit`. The SDK obtains the bootstub pointer from shared system state, checks its signature and calls the ARM9 reboot entry. With an invalid signature it requests shutdown and spins. GameYob installs its own legacy ARM7 power FIFO handler over the SDK handler. Its behavior and the loader's bootstub contract matter on the fallback and handoff paths. The r61 binary emits the same high-level signature check and shutdown fallback. The binaries differ in SDK internals, layout and DSi header fields. Neither source inspection nor the black screen establishes whether the SDK exit was reached or which branch ran. Reproduction through TWiLight rules out a failure limited to launching without it. [libnds 1.8.3 exit](https://github.com/devkitPro/libnds/blob/04ff07cd2ac0f3f0c13adc7d54fd2c5b850341d8/source/common/libnds_exit.arm.c)

The follow-up reproduced the Quit hang with the original Tetris (World), a ROM-only title without cartridge SRAM. For the stock ROM, `loadSave()` returns before opening a save file and the identified pending-autosave use-after-free is gated out. The same symptom on r61 and r65, and normal Quit from the working TWiLight binary, keep the native cleanup and loader boundary under investigation. The exact test ROM header was not inspected. [Stock Tetris cartridge analysis](https://gekkio.fi/blog/2015/mooneye-gb-cartridge-analysis-tetris/)

The tagged TWiLight loader installs the bootstub at its reserved heap end. Its ARM9 return entry remaps VRAM for the next loader, sends the reset message to ARM7 over hardware FIFO, and waits for IPC synchronization. The linked libnds FIFO implementation handles that reset message at the transport level. GameYob's custom `FIFO_PM` handler is relevant to the shutdown fallback, separate from that reset dispatch. An absent or mismatched bootstub, an incomplete ARM7 handshake, or a failure before SDK entry remain distinct cases. The sound loop alone cannot distinguish them. Keep the emulator installation path and boot mode identical in further comparisons. The tagged loader has a path-specific SCFG-lock exception for `fat:/_nds/TWiLightMenu/emulators/gameyob…` on applicable flashcard launches. [TWiLight install and launch](https://github.com/DS-Homebrew/TWiLightMenu/blob/v27.25.1/universal/source/nds_loader/nds_loader_arm9.c#L472-L543) · [TWiLight bootstub](https://github.com/DS-Homebrew/TWiLightMenu/blob/v27.25.1/universal/bootstub/bootstub.s) · [libnds reset dispatch](https://github.com/devkitPro/libnds/blob/v1.8.2/source/common/fifosystem.c)

### Independent Quit comparison

Disassembly of the working TWiLight GameYob ARM9 payload finds the same exit ABI as the failing r61 binary. The working code at `0x0202DEC0` loads the bootstub pointer from shared address `0x02FFF018`, checks the two words of the `bootstub` signature, and calls the ARM9 entry at offset +8 (`BLX` at `0x0202DED8`). The r61 equivalent loads that same pointer at `0x02029DF4` and branches at `0x02029E14`. Both have a shutdown-request fallback followed by a spin. The working reference therefore provides no evidence for replacing the native exit ABI.

The r61 ARM7 ELF also includes the loader's special reset packet receiver. The handler matches payload `0x0004000C`, writes `0x0100` to IPC sync at `0x04000180`, waits for the peer nibble to become 1, clears sync and calls `swiSoftReset()`. The mask and sync register appear adjacent in the working ARM7 payload too. The presence of those instructions does not show whether the failing hardware run reached the receiver or completed the handshake. The custom `FIFO_PM` handler does not intercept that special reset packet. [libnds reset dispatch](https://github.com/devkitPro/libnds/blob/v1.8.2/source/common/fifosystem.c) · [TWiLight reset handshake](https://github.com/DS-Homebrew/TWiLightMenu/blob/v27.25.1/universal/bootstub/bootstub.s)

If the uninstrumented build still hangs after quiescing the renderer, a debugger capable of observing both CPUs could distinguish the later boundaries. Follow the same Tetris (World) launch path and settings as the working reference. The addresses below belong to the uninstrumented r61 diagnostic.

| Boundary | r61 address or value | What it distinguishes |
| --- | --- | --- |
| Menu callback, native save and unload | ARM9 `0x020162D0`, `0x0200B510`, `0x0200B210` | Whether execution stops inside cleanup, before any loader handoff. |
| SDK exit and bootstub branch | ARM9 `0x02029DE0`, `0x02029E14` | Whether SDK exit runs, whether the signature and both reboot entries are valid, and whether the fallback at `0x02029E1C` is taken. |
| Reset receipt and soft reset | ARM7 `0x037FA738`, `0x037FA74E` | Whether ARM7 receives the reset request and whether synchronization permits it to leave GameYob. Inspect IPC sync if execution stalls. |

### Instrumented Quit fault and teardown order

The retained instrumented ELF has SHA-256 `b62b91501b830f6be4f80f6baa22026c8a76fcf656cf8406eb6523b4c4ad5963`. Its adjacent NDS compared byte for byte with the local trace artifact. Pinned r61 `addr2line -a -f -C -i -e arm9/gameyob.elf` resolves the reported PC as follows.

| Value | Meaning in the instrumented build |
| --- | --- |
| `0x020082D0` | `drawSprites(unsigned char*, int)`, `gbgfx.cpp:1216`. The opcode `e5dee061` is ARM `ldrb lr, [lr, #0x61]`, reading `gameboy->sgbMap`. |
| `lr = 0x0000D840`, address `0x0000D8A1` | The effective address is `0xD840 + 0x61`. LR is a temporary address register here. |
| `r10 = 0` | `drawSprites` loads r10 (sl) directly from the global `gameboy` pointer at `0x020815E0`. The fault-address calculation adds the map index and field offset to that zero base. |
| Register PC `0x020082D8` | libnds subtracts eight bytes from the saved PC for a data abort. This agrees with the displayed fault PC `0x020082D0`. |
| `r3 = 0x02069102`, `r9 = 0x02069050` | The renderer was using saved scanline sprite data. r9 is the start of `scanlineBuffers`. r3 is at `+0xA2` for the sprite data and `+0x10` within it. |
| `r1 = 0x070002E0`, `r11 = 0x07000400` | Current OAM entry and end of the sprite loop. Both match the linked renderer. |

The stack corroborates the path. `drawSprites()` reserves 20 local bytes and pushes 36 bytes. Its saved LR at `SP + 0x34 = 0x02FF36E4` is `0x02009334`. This is the instruction after the ARM `BL` at `0x02009330` in `vcountHandler()`. The linked `drawLine()` branch restores its own frame before tail-branching to `drawSprites()`. The VCOUNT handler's saved return at `0x02FF36EC` resolves to `IntrRet` (`0x01007E30`), confirming interrupt context. The saved system LR at `0x02FF36F4` is `0x0202F954` in `wcrtomb`, immediately after dispatching the locale conversion callback. The saved r5 slot at `0x02FF36C8` resolves to `__utf8_wctomb`. This identifies the interrupted context's link register and supports a conversion in progress. It does not identify the interrupted PC or the complete foreground call chain. The first five stack words are renderer scratch space. `SP = 0x02FF36B0` lies inside the linked foreground/system stack interval. [Renderer source](https://github.com/Stewmath/GameYob/blob/45599fb/platform/ds/arm9/source/gbgfx.cpp#L1161-L1219) · [libnds IRQ dispatcher](https://github.com/devkitPro/libnds/blob/v1.8.2/source/common/interruptDispatcher.s)

The confirmed failure is **a render IRQ accessing the guest after final teardown**. In the linked sequence `mgr_exit()` calls `mgr_unloadRom()`, destroys the `Gameboy` and then stores zero to the global at `0x0200BD8C`. With a running Tetris guest at entry, the observed zero in the IRQ indicates that native teardown reached that store. Neither the VCOUNT path nor the renderer gate prevented the interrupt from drawing afterward. The wrapper records 05 only after calling the real `mgr_exit()` and reopening and synchronizing the SD log. The `wcrtomb` evidence is consistent with the VCOUNT interruption during FAT pathname processing for **05**, before the line became durable. The incomplete log cannot prove the exact foreground instruction. The linked abort is in the renderer, with no evidence of reaching SDK exit or the bootstub.

### Relation to the ROM reload fault

Both paths pass through `mgr_unloadRom()`, but cartridge replacement retains the main `Gameboy` object and does not execute the final `gameboy = NULL` in `mgr_exit()`. In the prior reload case, the recovered thread is inside libfat's file read and already has a destination of `0x800`. The Quit trace shows a null renderer owner in a VCOUNT IRQ. It provides no evidence that the reload pointer came from that owner, from a render interrupt, or from the separate pending-autosave use-after-free. Retain the reload investigation until the ROM or SRAM allocation and original `file_read()` destination can be captured together. [Reload trace](#loading-another-rom)

### Menu audio and instrumentation effects

Opening the native menu can pause guest execution in Single Screen mode or with the Menu/Pause mapping. `mgr_pause()` only changes `emulationPaused`, and `displayMenu()` updates the display without muting the ARM7 channels. ARM7 can keep playing the last PSG state or a repeating wave/noise sample while guest sound events stop. The reported loop began before Quit and therefore before any Quit checkpoint or sample-buffer destruction. A held or repeating hardware sound is consistent with this path. The observation does not identify the channel or establish whether a longer musical phrase repeated. Compare menu entry and resume in the same game with Single Screen on and off, and record whether a sustained tone or continuing guest audio is heard. [Native menu entry](https://github.com/Stewmath/GameYob/blob/45599fb/platform/common/gbmanager.cpp#L364-L379) · [Pause flag](https://github.com/Stewmath/GameYob/blob/45599fb/platform/common/gbmanager.cpp#L178-L185) · [ARM7 repeating channels](https://github.com/Stewmath/GameYob/blob/45599fb/platform/ds/arm7/source/sound.c#L108-L143)

The instrumentation adds ARM9 code, changes its layout and spends extra time formatting, opening, writing and syncing the log around cleanup. In particular it creates a longer opportunity for a display IRQ after guest destruction and before SDK exit. It leaves ARM7 and the pre-Quit menu callback unchanged. This can explain how the trace exposed a real teardown race without demonstrating that the uninstrumented black-screen hang had the same cause. Compare an approved minimal fix first on an uninstrumented r61 candidate, then use tracing only if the result still needs isolation.

### ARM9 Quit diagnostic and recovery after a freeze

A full restart or power cycle cannot be relied on to preserve GameYob RAM. TWiLight's bootstub and loader can also reuse that memory during a warm handoff. An ARM9-only trace cannot export unflushed data after ARM9 stalls. The diagnostic therefore serializes its checkpoints to a dedicated file before continuing into each native phase. The trace is readable off the SD card after a full restart, with no attached debugger or state retained in RAM. The build remains local under the existing redistribution restrictions.

The external trace source and link wrapper are retained locally under `tests/gameyob-m3d2a/`. They intercept `system_cleanup()`, `mgr_save()`, `mgr_exit()`, libc `exit()` and `__libnds_exit()`, then call the original routines. Only the ARM9 link gains the trace object. Each checkpoint opens `sd:/GameYob-M3d2a-quit.log`, appends one line, calls `fsync()` and closes it. Checkpoint 01 creates or truncates the file. The pinned libfat implementation flushes the file through its cache and disk interfaces. The final checkpoint samples the bootstub pointer, signature, ARM9 and ARM7 entries, and IPC sync before delegating to the original SDK exit. It makes no writes after that handoff. The log stops on a reported logging error and native Quit continues. Writes can add latency or stall, and a missing next record can also mean that it failed to persist. Retest any changed behavior against the original r61 diagnostic on the same media. [Pinned libfat synchronization](https://github.com/devkitPro/libfat/blob/fef8efe371e97b5b2281c6a8f6e4ba6c46f7dd12/source/fatfile.c#L1197-L1218)

Use an isolated, untagged checkout of the audited source as in the [r61 build recipe](#historical-toolchain-diagnostic). Mount `tests/gameyob-m3d2a` read-only as `/trace` in the same container and run `make -C platform/ds -j1 LD=/trace/quit-link.sh`. Keep the stock r61 NDS separately for comparison.

| Local diagnostic | Verified value |
| --- | --- |
| Artifact | `GameYob-M3d2a-r61-quit-trace.nds`, beside the workspace checkouts |
| SHA-256 | `e3270540e19171e8e9be8706846a39ae6e6ecbc39cb3403f9f669211fc654c5d` |
| Size | 474,112 bytes |
| Payload comparison with r61 | ARM9 385,736 bytes (+1,400). ARM7 (61,516 bytes) and ARM7i (4,040 bytes) are byte-identical. |
| ARM9 linked resources | 32,104 bytes of ITCM, with 408 bytes remaining. DTCM data including `.sbss` remains 544 bytes. The foreground stack gap remains 15,072 bytes. |
| Link verification | The native menu calls the cleanup and libc exit wrappers, cleanup calls the save and unload wrappers, and the SDK syscall path calls the SDK exit wrapper. Each delegates to the original routine. GameYob's tracked files are clean. |
| Reproducibility | A second clean r61 checkout produced a byte-identical NDS. The full clean build emitted the same 17 compiler warnings as the uninstrumented r61 build and no linker warnings. |

1. Copy the diagnostic to disposable DSi SD media under the same launcher pathname and use the same launch mode and stock Tetris (World) fixture as before. Set aside any previous `GameYob-M3d2a-quit.log` on that card so an absent log is distinguishable from old results.
2. Select **Quit to Launcher**. Record whether it returns or freezes and whether audio loops. If frozen, restart fully or power off before removing the card. Read the log from the SD root on the computer and retain it with the candidate SHA-256. A partially written last line is inconclusive.
3. The last complete line identifies the last recorded boundary. Record **no trace file** explicitly if it is absent. If checkpoint 08 is present and the signature is valid but the launcher still hangs, the remaining distinction is inside libnds exit, the bootstub or the ARM7 reset handshake. The log cannot see that handshake. Leave ARM7 unchanged for this diagnostic.

| Last recorded checkpoint | Interpretation |
| --- | --- |
| `01 cleanup-enter` | Native Quit entered cleanup. |
| `02 save-enter` / `03 save-return` | Save was entered / returned. |
| `04 unload-enter` / `05 unload-return` | Native exit cleanup was entered / returned. |
| `06 cleanup-return` / `07 libc-exit-enter` | Cleanup returned / libc exit was entered. |
| `08 sdk-exit-enter` | SDK exit wrapper was reached. The signature words for `bootstub` are `746F6F62/62757473`. This record precedes the SDK's check and any bootstub call. |

The r65 disassembly accounts for 152 bytes in the direct foreground chain from `main` through the native menu callback and SDK exit to the bootstub call site. This excludes earlier save, allocator and stdio cleanup paths, and code executed inside the bootstub. The ELF's ARM9 foreground gap is 15,072 bytes and the ARM7 IWRAM gap is 31,012 bytes. The reviewed exit frames do not indicate exhaustion. There is no device stack watermark or IRQ snapshot. [Baseline resource measurements](gameyob.md#linked-resource-and-stack-budget)

## Loading another ROM

The native `ROM → Exit` path mutes audio, optionally saves SRAM, closes the menu and enters `mgr_selectRom()`. That routine unloads the current cartridge, restores chooser state, and loads the selected ROM. `mgr_loadRom()` runs unload again, stops NiFi and constructs a new `RomFile` before loading its SRAM and initializing the guest. The ARM7 firmware stays running during this path. Loading and rendering reinitialize shared audio or scaling state while ARM7 retains its existing IPC handlers. [Cartridge replacement and unload](https://github.com/Stewmath/GameYob/blob/45599fb/platform/common/gbmanager.cpp#L188-L287)

- **Confirmed conditional lifetime defect.** `mgr_unloadRom()` deletes the old `RomFile` before `Gameboy::unloadRom()` syncs pending autosave. When `autosaveStarted` is set and `saveFile` is open, `gameboySyncAutosave()` reads the SRAM bank count via that freed ROM object. This order and the load from the freed object are present in the r65 ELF. This defect can affect Quit as well as ROM replacement. The r61 ELF also contains this read. The new Guru PC identifies a different instruction. [Autosave synchronization](https://github.com/Stewmath/GameYob/blob/45599fb/platform/common/gameboy.cpp#L831-L879)
- **Other unchecked inputs on the reload path.** The native file layer does not propagate `chdir` failure to the chooser, the chooser indexes its file flags on A without an empty-list check, and `RomFile::loadBanks()` uses its newly allocated buffer without checking `malloc`. These paths become relevant if the trace points to navigation or new-cartridge loading, including if the test uses different directories, a long path or an allocation failure. The first ROM having loaded successfully does not exercise unloading an existing cartridge. [Chooser selection](https://github.com/Stewmath/GameYob/blob/45599fb/platform/common/filechooser.cpp#L398-L426) · [ROM bank load](https://github.com/Stewmath/GameYob/blob/45599fb/platform/common/romfile.cpp#L246-L319)

### r61 Guru symbolization

Run these commands using the r61 toolchain and the ARM9 ELF from the build that generated the diagnostic NDS. The ELF used here has SHA-256 `006ce2cb79bf0944fe91f49f4ba966c208d3312f01b4babe91dc7a2781f42f48`.

```bash
/opt/devkitpro/devkitARM/bin/arm-none-eabi-addr2line -a -f -C -i \
  -e platform/ds/arm9/gameyob.elf 0x0203F104
/opt/devkitpro/devkitARM/bin/arm-none-eabi-objdump -d \
  --start-address=0x0203F0E4 --stop-address=0x0203F12C platform/ds/arm9/gameyob.elf
```

`addr2line` resolves the PC to the linked C library `memcpy` at `0x0203F094 + 0x70`, with no source line in the ELF. The reported data abort address is `0x00001000`.

```armasm
0203f0e4: e1a0c000  mov ip, r0
0203f0e8: e92d41f0  push {r4, r5, r6, r7, r8, lr}
...
0203f100: e51e8010  ldr r8, [lr, #-16]
0203f104: e48c8010  str r8, [ip], #16
```

The faulting instruction stores a word to the current destination in `ip` (r12) before advancing it by 16 bytes. The SDK's Guru decoder uses the saved base register for this post-indexed instruction. The reported address is a low destination address, outside the expected ARM9 RAM buffer range. The PC and reported address leave the original destination argument and caller unresolved. The previously found autosave use-after-free is a load of the SRAM bank count, at a different PC. The available trace shows no link between the two defects. Earlier memory corruption remains possible. [libnds 1.8.2 Guru decoder](https://github.com/devkitPro/libnds/blob/v1.8.2/source/arm9/gurumeditation.c)

The replacement ROM loader has a concrete invalid-destination route to check first. `RomFile::loadBanks()` allocates its full bank cache (2 MiB in DS mode, 8 MiB in DSi mode) even for a small ROM, and reads into the result without checking for allocation failure. Both newlib's read buffering and libfat's cache copies call this linked `memcpy`. The exception is compatible with a bad destination on such a path, but the caller has not been identified and allocation failure has not been observed. SRAM initialization has a separate unchecked allocation for SRAM-bearing ROMs. The exact Rosy Retrospection ROM header and save state were not provided. [ROM allocation and reads](https://github.com/Stewmath/GameYob/blob/45599fb/platform/common/romfile.cpp#L270-L319) · [SRAM allocation](https://github.com/Stewmath/GameYob/blob/45599fb/platform/common/gameboy.cpp#L706-L758)

### Caller recovered from the original Guru stack

The owner recovered `SP = 0x02FF3B40` and all six words saved by the aligned `memcpy` prologue. The words are consistent with the r61 ELF and with a data abort at the earlier symbolized store.

| Address | Saved register | Value | Meaning at the call site |
| --- | --- | --- | --- |
| `0x02FF3B40` | r4 | `0x00000008` | Eight sectors in this copy. |
| `0x02FF3B44` | r5 | `0x00074AA8` | Current sector. |
| `0x02FF3B48` | r6 | `0x00000016` | 22 sectors remaining in the cache-read loop before this copy. |
| `0x02FF3B4C` | r7 | `0x0209AA98` | libfat cache pointer. |
| `0x02FF3B50` | r8 | `0x00001000` | Destination passed to this `memcpy` call. |
| `0x02FF3B54` | LR | `0x020260C7` | Return to Thumb code at `0x020260C6`. |

`SP + 0x14` is `0x02FF3B54`. Clearing bit 0 of the saved LR yields `0x020260C6`, the instruction immediately after the four-byte Thumb `BL` at `0x020260C2`. The branch goes to `__memcpy_from_thumb` at `0x0204A2FC`. The veneer switches to ARM state and branches to `memcpy` at `0x0203F094` without replacing LR. Pinned r61 `addr2line` maps the call to **`_FAT_cache_readSectors()`, libfat `cache.c:172`**, and the return site to line 174. [Pinned libfat cache loop](https://github.com/devkitPro/libfat/blob/fef8efe371e97b5b2281c6a8f6e4ba6c46f7dd12/source/cache.c#L157-L179)

The caller loads r0 from its r8 before branching. The recovered r8 shows that **`0x00001000` was already the destination when this cache-page copy began**. The fault is in a file read. All three linked calls into `_FAT_cache_readSectors()` are in `_FAT_read_r()`. The evidence does not establish which file or which frontend buffer supplied the bad address. The cursor may already have advanced from the start of the outer read. It does not show that the underlying SD driver or `memcpy` created the pointer. The foreground SP is 448 bytes below `__sp_usr` and inside the linked stack range.

The prior autosave defect reads a bank count from a freed object and can initiate sector **writes**. The recovered caller is libfat's cache-to-buffer **read** path. This makes the autosave read-after-free a separate deferred defect. The trace establishes no causal link from it to this failure.

### Caller branch and destination reconstruction

The next six words are the saved registers from the cache function's two pushes. The second push saves its incoming r8 through LR, so the first word below is r8 and the last is the actual return address to `_FAT_read_r()`.

| Address | Saved register | Value | Meaning in `_FAT_read_r()` |
| --- | --- | --- | --- |
| `0x02FF3B58` | r8 | `0x00003400` | 13,312 bytes remaining at the cluster-alignment stage. |
| `0x02FF3B5C` | r4 | `0x00000200` | 512 bytes per sector. |
| `0x02FF3B60` | r5 | `0x0000001A` | 26 sectors passed into the cache read. |
| `0x02FF3B64` | r6 | `0x00000040` | 64 sectors per cluster. |
| `0x02FF3B68` | r7 | `0x0209AA20` | FAT partition pointer. |
| `0x02FF3B6C` | LR | `0x02025385` | Return from the cache read at the cluster-alignment stage. |

- **`0x02025385` matches.** Clearing the Thumb bit gives `0x02025384`, a `cmp r0, #0` immediately after the four-byte `BL _FAT_cache_readSectors` at `0x02025380`. The pinned toolchain resolves this site to `fatfile.c:498`, the initial read of whole sectors in the current cluster after any partial-sector read. Since `0x3400 / 0x200 = 26`, the saved values agree with the division path at `0x02025484`, which joins the call through `0x0202548C`.
- **`0x020253B5` does not match.** Clearing the Thumb bit gives `0x020253B4`, `movs r5, #0` in the later whole-cluster loop setup. The preceding instructions at `0x020253B0` and `0x020253B2` are `mov` and `str`, with no branch-and-link to the cache. [Pinned libfat read path](https://github.com/devkitPro/libfat/blob/fef8efe371e97b5b2281c6a8f6e4ba6c46f7dd12/source/fatfile.c#L470-L545)

The successful part of this cache call advanced by **four sectors** (`26 - 22`) or `0x800` bytes before the fault. The first sector of this call was `0x74AA4` (`0x74AA8 - 4`). Its first destination was **`0x00000800`** (`0x00001000 - 0x800`). The caller passes `r9` directly as the cache destination at `0x0202537C`. The bad pointer therefore existed in `_FAT_read_r()` before the cache loop, and the fault occurred as the copy advanced across the low 4 KiB boundary. The r61 MPU setup maps the low 4 KiB as the alternate vector region. This layout explains how a low destination can survive earlier stores and fault when the destination reaches `0x1000`. It does not show how the application obtained the pointer.

The additional words resolve the `_FAT_read_r()` entry destination:

| Address | Value | r61 frame meaning |
| --- | --- | --- |
| `0x02FF3B80` | `0x0209AA98` | Cache pointer at `SP + 0x10`. Matches cache r7 in the earlier frame. |
| `0x02FF3B84` | `0x00003400` | EOF-adjusted request length at `SP + 0x14`. |
| `0x02FF3B88` | `0x02054058` | Reentrancy pointer at `SP + 0x18`, symbolized as newlib `_impure_data`. |
| `0x02FF3B8C` | `0x00000000` | Intra-sector position at `SP + 0x1C`. |

The adjusted request length equals the 13,312 bytes remaining at the first whole-sector stage. No earlier partial-sector copy advanced the destination within this call. **`_FAT_read_r()` received `0x800` as its destination.** The `0x1000` fault was reached after that read had already advanced through four sectors. This places the bad pointer before libfat. It leaves the original application pointer unresolved.

The matching ELF's newlib `_fread_r` copies any already-buffered bytes to the caller's destination and advances the destination (`0x0203C58C`). Its bulk-read branch then temporarily installs that advanced destination as the stream buffer (`0x0203C59C`) and calls `__srefill_r`. That function passes the buffer to the stream read callback; in the normal file-stream path `__sread` passes it through to `_read_r`, which retains the destination in r2 when dispatching to libfat. This is a concrete route by which an upstream null or low pointer can reach libfat as `0x800`. The current stack words do not show whether this branch ran, how many bytes stdio advanced or whether the file was the ROM or SRAM. The `_FAT_read_r()` saved caller return word is at `0x02FF3BBC`, outside the default Guru dump. A focused reload trace at the GameYob `file_read()` entry should record the filename, original pointer and requested count, along with the corresponding ROM-cache or SRAM allocation result. Unrelated native defects remain deferred.

## ARM7 implicit declarations and effective button mapping

`timerCallback()` calls `doCommand(u32)` before its declaration. `updateChannel()` likewise calls `startChannel(int)`. Both calls pass a single 32-bit argument in r0 and ignore the return register. The compiled Thumb call sites target the expected implementations. A separate clean r65 build injected two matching declarations with a temporary external header limited to the ARM7 `sound.c` compile. This removed both implicit-declaration and both conflicting-type warnings, leaving 13. The full packaged NDS compared byte for byte with the failing baseline. These two warnings cannot explain either regression through a code-generation difference in this candidate.

In the audited source's built-in DS `Main` profile, X maps to Start and Y to Select. `/gameyobds.ini` can replace that profile through `[controls]`, `config=<index>` and the selected named profile. An existing profile starts with all controls unassigned and applies its listed mappings. Defaults are inserted when the file supplies no profiles. `Y=Scale` is a valid persisted mapping and matches the observed native scaling toggle. The device INI was unavailable, so the exact active profile and X binding are unknown. Both the local TWiLight reference and the candidate contain the same INI pathname. An A/B run should document the actual effective mappings under both a clean config and the saved profile. [Profile parser and defaults](https://github.com/Stewmath/GameYob/blob/45599fb/platform/common/config.cpp#L135-L243) · [Scaling binding](https://github.com/Stewmath/GameYob/blob/45599fb/platform/common/gbmanager.cpp#L368-L384)

## Historical-toolchain diagnostic

Two clean, network-disabled builds of the unchanged audited source produced a byte-identical diagnostic with devkitARM **r61-5**, GCC **13.1.0**, libnds **1.8.2-1**, libfat-nds **1.1.5-1**, devkitARM CRT **1.2.1-1** and rules **1.4.1-1**, ndstool **2.2.0-2**, and grit **0.9.2-1**. The official image tag `20230526` is dated the same day as the audited source commit. This is a period-compatible toolchain for the audited source. It does not identify or reproduce the SDK of the packaged TWiLight binary. [Official devkitARM image tag](https://hub.docker.com/r/devkitpro/devkitarm/tags?name=20230526)

Use the [baseline build recipe](gameyob.md#pinned-build-and-reproducibility) with the same clean, untagged checkout, mount path and `SOURCE_DATE_EPOCH=1685141148`. Use `--platform linux/amd64`, image `devkitpro/devkitarm@sha256:ebc5669e4cef225fc016564bd489d016b949e39699367233230d0b32f0356a8b` and the native `make -C platform/ds -j1` with no compiler override. GCC 13 already treats the two implicit declarations as warnings. Both builds completed with 17 warnings and no linker warnings. `git diff --exit-code` verified no tracked changes.

| Diagnostic | Result |
| --- | --- |
| Local file beside the checkouts | `GameYob-M3d2a-devkitARM-r61-diagnostic.nds` |
| SHA-256 | `7d8361c9a5221faedd1fdef5aa0ed10d8c6494ed12b6a67e475825e89b1c76dd` |
| Size | 472,576 B |
| Main ARM9 and ARM7 payload | 384,336 B and 61,516 B |
| ARM9 and ARM7 foreground gaps | 15,072 B and 30,924 B |
| Hardware and redistribution | The diagnostic reproduced both failures. It remains local under the same redistribution restrictions as the r65 baseline. |

## Deferred native correction proposals

1. **Quit teardown first.** In DS `system_cleanup()`, keep the save first and quiesce guest drawing before `mgr_exit()`. Reuse the existing `clearGFX()` gate checked by HBlank drawing and VCOUNT. It also disables the guest layers and sprites. Audit the pending VBlank display tasks and use the smallest guard needed for any callback that can still dereference the guest. Keep VBlank, FIFO, storage and loader interrupts available and preserve the SDK exit path. First test the uninstrumented correction with the same Tetris fixture. Use a trace only if another boundary needs isolation.
2. **Menu audio as a separate behavior change.** If the owner wants a paused native menu to be quiet, apply the existing mute/unmute path only where menu entry actually owns a pause. Verify resume and any previously muted state. Treat a full ARM7 stop and acknowledgement before freeing the sample buffer as a separate Quit hardening decision after verifying the renderer fix. Audio alone is not the launcher-return acceptance criterion.
3. **ROM reload.** Trace the low destination back to the file and application buffer. If the ROM bank or SRAM allocation failed, guard that allocation before passing the pointer to `file_read()` and unwind through the native chooser. If allocation succeeds, fix the specific lifetime or offset defect the new trace identifies. Keep libfat, alternate cache sizing and the separate autosave defect out of this correction.
4. **Validation.** The earlier failures and unrun SRAM checks remain part of the historical record for these binaries. The separate hotfix candidate passed its Quit, reload and both SRAM checks. The original artifacts and redistribution restrictions remain in effect.
