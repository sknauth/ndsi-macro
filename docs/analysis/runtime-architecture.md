# Runtime architecture — AP04

Status: preliminary comparative source review, 2026-12-12. The six reference revisions are unchanged from [baseline.md](baseline.md). No code changes, builds, timing measurements or hardware validation were performed. This document identifies candidate integration boundaries, not a selected API.

## 1. Platform background

The DS has an ARM946E-S (ARM9, about 67 MHz) and an ARM7TDMI (about 33 MHz). The DSi can run ARM9 at about 133 MHz and provides 16 MiB of main RAM instead of 4 MiB. Access to extended resources depends on execution mode and SDK configuration. ARM9 has 32 KiB ITCM and 16 KiB DTCM; these are private fast memories, not shared audio buffers. Main RAM can be accessed by both processors, subject to cache/coherency requirements. Shared WRAM banks are separately configurable. The two 2D engines are distinct from the physical LCDs; their routing can be changed. ARM7 typically provides sound, touch and power services, but applications may assign it additional work.

References: [GBATEK](https://mgba-emu.github.io/gbatek/), [BlocksDS ARM7 tutorial](https://blocksds.skylyrac.net/tutorial/intermediate/using_the_arm7/), [BlocksDS memory map](https://blocksds.skylyrac.net/docs/internal/memory_map/). This is platform background, not evidence that every emulator uses every resource.

VBlank is the physical display's vertical blanking interval; an emulated system's frame boundary is a separate event. VCount interrupts occur at a configured scanline. Timers, interrupts and DMA can support audio and graphics independently of the foreground loop. FIFO messages carry commands or addresses; bulk data may reside in shared memory. Cache maintenance or an uncached mapping alone does not provide a complete synchronization protocol.

## 2. Runtime comparison

| Emulator | ARM9 foreground execution | ARM7 responsibilities evidenced in source | Timing approach |
| --- | --- | --- | --- |
| GimliDS | C64::main_loop; line-based VIC, SID, CIA and CPU processing; optional interleaved 1541 | Custom core installs Maxmod; input and system services | C64::VBlank synchronizes against DSIvBlanks; turbo bypasses wait |
| StellaDS | dsMainLoop state machine; theConsole->update when not halted | Custom FIFO sound-channel control; system input/services | PAL timer pacing, NTSC VBlank counter; independent timer-driven audio |
| GameYob | mgr_runFrame then mgr_updateVBlank; one or two GB instances | Custom hardware sound, timing, shared data, scaling DMA, Wi-Fi/input services | Emulated RET_VBLANK boundary; DS-side VBlank and sound timing separately managed |
| S8DS | waitVBlank, rendering helpers, guiRunLoop, conditional run | SDK arm7_maxmod.elf | VBlank flag/wait; VCount refresh handler; assembly scanline loop |
| NesDS | Input, shortcuts, touch/menu, multiplayer and conditional play/EMU_Run | Custom APU synthesis, timer-driven audio, FIFO and system services | Mode-dependent VBlank waits, PAL timing, fast-forward and rewind |
| NitroGrafx | waitVBlank, guiRunLoop, conditional run | SDK arm7_maxmod.elf | VBlank flag/wait; assembly CPU/VDC scanline loop |

## 3. Source evidence by emulator

### GimliDS — `667388958406896e40b220f55541c26943eabb5c`

- [ARM9 entry](https://github.com/sknauth/GimliDS/blob/6673889/arm9/source/main.cpp#L135-L217): initialization, configuration, arguments, Frodo::ReadyToRun, C64::Run.
- [C64::main_loop and Pause/Resume](https://github.com/sknauth/GimliDS/blob/6673889/arm9/source/C64.cpp#L1486-L1543): ordered per-line VIC/SID/CIA calls and CPU execution. TrueDrive can interleave the emulated 6510 and 1541 CPUs on ARM9; these are not the physical ARM9 and ARM7. Paused branch scans keys and continues; Pause/Resume also control SID audio.
- [C64::VBlank](https://github.com/sknauth/GimliDS/blob/6673889/arm9/source/C64.cpp#L1039-L1080): input scanning, keyboard buffer/matrix, joystick polling, CIA TOD and cartridge frame processing. Waits for DSIvBlanks to change except in turbo mode. This is a C64-side callback, not necessarily a DS hardware IRQ handler.
- [SID audio](https://github.com/sknauth/GimliDS/blob/6673889/arm9/source/SID.cpp#L1408-L1452): ARM9 SoundMixCallback calls calc_buffer or repeats last sample when paused; Maxmod stream uses MM_TIMER2, automatic filling and mode-dependent sample rate.
- [ARM7 entry](https://github.com/sknauth/GimliDS/blob/6673889/arm7/source/arm7main.c#L34-L105): initializes touch, clock, FIFO and Maxmod; VCount inputGetAndSend; idle loop waits for VBlank. The commented-out direct IPC/sound-handler block is not active code.

Candidate boundary: evaluate the existing input/frame and menu transition paths rather than changing per-line CPU/chip order. Preserve existing pause/audio semantics and turbo behavior. Existing repeated scanKeys calls require explicit ownership analysis (AP05).

### StellaDS — `f8883d341727971e49e7ac4be88f5817d5b8236a`

- [ARM9 entry](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/main.cpp#L25-L79) calls dsMainLoop after initialization and optional content load.
- [State machine and pacing](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/StellaDS.cpp#L1323-L1410): MENUINIT, MENUSHOW, PLAYINIT, PLAYGAME. PAL uses TIMER0; NTSC uses ds_vblank_count; full-speed and catch-up modes can bypass pacing. TIMER1 is also initialized.
- [Frame update](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/StellaDS.cpp#L2127-L2141): theConsole->update only if bHaltEmulation is false.
- [Audio setup](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/StellaDS.cpp#L502-L575) uses TIMER2 IRQ for TIA sound processing and FIFO_USER_01 for ARM7 volume control. [Shared sound buffer](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/StellaDS.cpp#L85-L87) is aligned and deliberately not in ARM9-private fast memory.
- [ARM7 sound FIFO](https://github.com/sknauth/StellaDS/blob/f8883d3/arm7/source/emusoundfifo.c#L12-L84) sets hardware sound-channel source, length, rate, volume and other parameters; [ARM7 main](https://github.com/sknauth/StellaDS/blob/f8883d3/arm7/source/main.c#L58-L96) handles system services.
- [TIA sound implementation](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/emucore/TIASound.cpp#L137-L185) uses VRAM as temporary sound-related storage.

Candidate boundary: existing menu/play state transitions and input processing in dsMainLoop. Preserve timer ownership, VRAM and audio buffer assumptions. LCD swap alone is not a full menu-state transition.

### GameYob — `45599fbb2f08b2f8042e7f9f47578ef078f2e889`

- [DS ARM9 entry](https://github.com/sknauth/GameYob/blob/45599fb/platform/ds/arm9/source/main.cpp#L60-L124) allocates uncached SharedData, passes an address via FIFO_USER_03, initializes platform/config/graphics and loops over mgr_runFrame and mgr_updateVBlank.
- [Frame scheduler](https://github.com/sknauth/GameYob/blob/45599fb/platform/common/gbmanager.cpp#L66-L124): early return if paused or no GB; runEmul until RET_VBLANK. Two linked GB instances may be interleaved according to emulated cycle counts.
- [Frontend update](https://github.com/sknauth/GameYob/blob/45599fb/platform/common/gbmanager.cpp#L297-L375): drawScreen, system polls, inputUpdateVBlank, menu updates or game controls. This function name alone does not imply execution in a hardware IRQ.
- [ARM7 VBlank handler](https://github.com/sknauth/GameYob/blob/45599fb/platform/ds/arm7/source/main.c#L48-L64) resets sound-cycle tracking and conditionally copies graphics data by DMA3 for scaling, then updates Wi-Fi. [ARM7 initialization](https://github.com/sknauth/GameYob/blob/45599fb/platform/ds/arm7/source/main.c#L161-L205) receives shared data pointer and installs sound FIFO and system handlers.
- [ARM9 sound engine](https://github.com/sknauth/GameYob/blob/45599fb/platform/ds/arm9/source/dssoundengine.cpp#L26-L45) limits pending FIFO messages; [synchronization](https://github.com/sknauth/GameYob/blob/45599fb/platform/ds/arm9/source/dssoundengine.cpp#L514-L556) uses shared state and commands. [ARM7 sound](https://github.com/sknauth/GameYob/blob/45599fb/platform/ds/arm7/source/sound.c#L35-L103) schedules channel updates with shared timing state.

Candidate boundary: manager and DS platform frontend. Preserve the existing scaling and sound protocol; do not treat ARM7 as free capacity.

### S8DS — `2a986f77ff3f3ca01d57bf05a51613e6fa60d156`

- [Main.c](https://github.com/sknauth/S8DS/blob/2a986f7/source/Main.c#L47-L135): graphics/audio/IRQ/menu/settings initialization, VBlank wait, Game Gear rendering helpers, guiRunLoop, conditional run, and idle animation. VBlank handler flushes palette buffer before graphics handler; VCount refresh handler is configured.
- [cpu.s](https://github.com/sknauth/S8DS/blob/2a986f7/source/cpu.s#L34-L158): assembly run and stepFrame paths; machine-specific frame loops coordinate Z80 and VDP scanlines. run may execute multiple frames depending on speed; do not assume one host iteration equals one guest frame.
- [Maxmod stream](https://github.com/sknauth/S8DS/blob/2a986f7/source/Main.c#L221-L253) uses soundRender, stereo 16-bit stream, MM_TIMER0 and automatic filling. [Sound.s](https://github.com/sknauth/S8DS/blob/2a986f7/source/Sound.s#L142-L180) checks pause state and selects machine-specific mixing paths.
- [Makefile](https://github.com/sknauth/S8DS/blob/2a986f7/Makefile) selects SDK arm7_maxmod.elf, not a custom ARM7 build.

Candidate boundary: guiRunLoop / emulator-specific hooks in NDS_Shared, with conditional run preserved. The exact SDK firmware internals were not audited.

### NesDS — `73b881baa7f92efef75c3bdfa8dbea1ce5ffcd9d`

- [ARM9 entry and main loop](https://github.com/sknauth/NesDS/blob/73b881b/arm9/source/arm9main.c#L113-L226): sends IPC region via FIFO_USER_06, initializes DS, filesystem and core, selects content, scans keys into IPC_KEYS, handles shortcuts, autosave, touch/menu, multiplayer and play.
- [play](https://github.com/sknauth/NesDS/blob/73b881b/arm9/source/arm9main.c#L257-L337): mode-dependent VBlank waits and EMU_Run; fast-forward and rewind alter scheduling; periodic rewind snapshots, PAL frame skipping and software-rendering paths must be preserved.
- [ARM9 sound interface](https://github.com/sknauth/NesDS/blob/73b881b/arm9/source/sound.s#L16-L30) calls writeAPU and reads IPC_REG4015.
- [ARM7 entry](https://github.com/sknauth/NesDS/blob/73b881b/arm7/source/arm7.c#L17-L75) receives IPC address. [ARM7 mixer](https://github.com/sknauth/NesDS/blob/73b881b/arm7/source/arm7main.c#L140-L235) renders NES APU and mapper-specific audio; [FIFO and timer setup](https://github.com/sknauth/NesDS/blob/73b881b/arm7/source/arm7main.c#L347-L421) uses FIFO_USER_07 for APU writes, FIFO_USER_08 for pause/reset commands, and TIMER1 IRQ. The alternative shared APU-write ring path is inactive in readAPU (`if(1)`).

Candidate boundary: existing shortcut/menu stage before play. Preserve multiplayer, rewind, autosave and the ARM7 APU communication contract. Exact input ownership and exit behavior remain AP05/AP11 topics.

### NitroGrafx — `38efdbb686845f12b75ad9bb642734410f783197`

- [Main.c](https://github.com/sknauth/NitroGrafx/blob/38efdbb/source/Main.c#L46-L116): graphics/audio/IRQ/menu/settings initialization, optional ROM argument, then waitVBlank, guiRunLoop and conditional run. VBlank flushes palette and OAM buffers before the graphics handler.
- [cpu.s](https://github.com/sknauth/NitroGrafx/blob/38efdbb/source/cpu.s#L37-L155): HuC6280/VDC scanline scheduling, run and stepFrame.
- [Maxmod stream](https://github.com/sknauth/NitroGrafx/blob/38efdbb/source/Main.c#L210-L242): soundRender, stereo 16-bit, MM_TIMER0, automatic filling. [Sound.s](https://github.com/sknauth/NitroGrafx/blob/38efdbb/source/Sound.s#L60-L146) checks pause state and mixes PC Engine PSG/CD audio.
- [Makefile](https://github.com/sknauth/NitroGrafx/blob/38efdbb/Makefile) uses SDK arm7_maxmod.elf. The shared frontend is the same NDS_Shared revision as S8DS.

Candidate boundary: same frontend hook family as S8DS, while preserving core-specific CD/audio and video timing.

## 4. Integration implications

- Keep the existing ARM7 executable and communication protocol. An ARM9-side library is a candidate direction, not a finalized architectural decision.
- Do not install a global replacement main loop, timer, IRQ handler, FIFO channel or DMA assignment. Existing allocations differ substantially.
- Distinguish host display timing, guest frame boundaries and frontend update cadence. Do not equate any function named VBlank with a DS hardware IRQ or assume a fixed 60 Hz update rate.
- Evaluate existing foreground frontend boundaries for input filtering and display/menu transitions; avoid blocking or allocating in time-critical IRQ/scanline/audio paths.
- Let each emulator own pause/resume, sound state, persistence and core scheduling. The shared frontend may request a transition; the adapter must preserve native semantics.
- Keep shared buffers out of ARM9-private TCM. Preserve cache visibility, alignment and synchronization requirements for data consumed by ARM7 or DMA. Do not introduce global cache flushes as a default solution.
- Do not infer free VRAM from a disabled LCD. StellaDS uses VRAM for audio; GameYob scaling involves VRAM and ARM7 DMA. A resource ownership audit is needed before display changes.
- For KC85DS, start with the simplest adequate runtime and measure performance before deciding whether to offload work to ARM7. S8DS/NitroGrafx demonstrate one candidate model, not a benchmark of KC85 feasibility.

## 5. Outstanding questions and verification

- AP05: map actual input sampling, edge/held semantics, hotkey conflicts and input suppression.
- AP06: inspect VRAM allocation, graphics engines, DMA channels, backlight control and safe display transitions.
- AP08: trace audio initialization, interrupt/callback context, buffer ownership and pause/resume across all modes.
- Map all timer/IRQ/FIFO/DMA allocations before selecting an integration API; this review only identifies representative uses.
- Trace exact frame/IRQ relationships where only the top-level scheduler was inspected. SDK implementation internals have not been audited.
- Establish unmodified builds and hardware baselines with recorded launch mode, settings, frame pacing, audio behavior and input latency; compare subsequent changes to these baselines. No performance or compatibility claims are established by this source review.
