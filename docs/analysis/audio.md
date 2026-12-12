# Audio, pause and resume

Status: AP08 preliminary static source analysis, 2026-12-12. Proposed requirements, not an accepted API or implementation. Reference revisions are defined in [baseline.md](baseline.md). Related findings: [runtime architecture](runtime-architecture.md), [input](input.md), [display](display.md), [menus](menus.md). No builds, hardware tests, power measurements or listening tests have been performed.

## 1. Scope and terminology

The emulator's execution state, audio generation, hardware playback, menu visibility and system sleep are distinct concerns. Muting output does not necessarily stop guest time or sound synthesis; pausing the guest does not necessarily stop hardware sound channels or callbacks. Sleep is a separate platform transition. The following descriptions refer to pinned source revisions, not necessarily the installed binaries.

## 2. Comparative overview

| Emulator | Audio processing | Playback / communication | Native pause mechanism |
| --- | --- | --- | --- |
| GimliDS | ARM9 SID renderer | Maxmod stream and ARM7 services | C64::Pause/Resume and SID renderer pause flag |
| StellaDS | ARM9 TIA generation, timer-driven sample processing | ARM7 hardware channels, FIFO_USER_01 and shared samples | Blocking native dialogs, timer IRQ gating and channel volume control; separate halt flag |
| GameYob | ARM9 register/event logic, ARM7 sound channels and timing | SharedData, FIFO_USER_01 | mgr_pause/unpause; independent audio controls |
| S8DS | ARM9 native assembly mixers | Maxmod, SDK ARM7 firmware | pauseEmulation and soundSetMuteGUI |
| NesDS | ARM7 APU and expansion sound rendering | FIFO_USER_07 register writes, FIFO_USER_08 control, shared IPC | ARM7 APU pause/unpause commands; guest pause integration not established |
| NitroGrafx | ARM9 PSG and CD audio mixing | Maxmod, SDK ARM7 firmware | pauseEmulation and soundSetMuteGUI |

## 3. GimliDS

- `C64::Pause()` sets `have_a_break` and calls `TheSID->PauseSound()`; `Resume()` clears the flag and calls `ResumeSound()`. The core loop skips guest execution while the break flag is set. The native keyboard menu already wraps its dialog in this pair.
- `MOS6581::PauseSound/ResumeSound` delegates to the renderer. `DigitalRenderer::Pause/Resume` sets a flag consumed by `SoundMixCallback` in ITCM.
- The Maxmod callback continues running while paused and repeats the last sample instead of calculating more SID output. The source states that this is intended to avoid clicks and pops. A held constant sample is not equivalent to explicitly stopping playback or filling with zero; actual audible behavior is untested.
- The stream uses `MM_TIMER2`, automatic filling, mono format, a buffer length of `0x138 * 2`, and a sample rate selected by DS/DSi mode. Separate Maxmod effects exist for floppy, key click and intro sounds. Do not assume the SID pause flag silences these effects.
- SID writes are timestamped and queued; renderer timing and re-anchoring are native concerns. Do not reset the SID, stream or timer merely to open a menu.
- Adapter candidate: reuse the existing pause/resume pair at a safe native boundary. Track ownership externally so nested pauses cannot resume an already paused core. Existing snapshot comments require a paused state and VBlank; investigate AP10 separately.

Evidence: [C64.cpp:1486–1543](https://github.com/sknauth/GimliDS/blob/6673889/arm9/source/C64.cpp#L1486-L1543), [C64.cpp:776–826](https://github.com/sknauth/GimliDS/blob/6673889/arm9/source/C64.cpp#L776-L826), [Display.cpp:830–850](https://github.com/sknauth/GimliDS/blob/6673889/arm9/source/Display.cpp#L830-L850), [SID.cpp:171–191](https://github.com/sknauth/GimliDS/blob/6673889/arm9/source/SID.cpp#L171-L191), [SID.cpp:1404–1473](https://github.com/sknauth/GimliDS/blob/6673889/arm9/source/SID.cpp#L1404-L1473).

## 4. StellaDS

- The ARM9 TIA audio path uses timer 2 interrupts (`Tia_process` or `Tia_process_wave`, depending on sound quality), with buffers accessible to ARM7. ARM7 configures native sound channels and handles FIFO_USER_01 commands.
- The ARM7 command handler supports channel volume, frequency, pan, pause, kill and resume. Channel pause/resume clears/sets the channel enable bit. This is separate from the ARM9 timer IRQ and guest execution.
- Native configuration, ROM selection and state dialogs disable IRQ_TIMER2 and set channel 1 volume to zero; on return the code restores the IRQ and volume only if `myCartInfo.soundQuality` is enabled. These blocking dialogs also suspend the normal frame loop. `bHaltEmulation` independently gates `theConsole->update()`.
- Preserve the selected sound mode and the user's mute setting. Do not equate FIFO SOUND_PAUSE with the existing menu transition. Re-enabling a channel is not a proven sample-exact resume.
- State dialog entry also checks whether the SaveKey EEPROM is busy; preserve that guard when exposing state actions (AP10).
- Adapter candidate: factor or wrap existing native dialog entry/exit semantics, not an independently allocated timer or sound channel. Timing counters after long pauses and pending IRQ behavior require testing.

Evidence: [StellaDS.cpp:85–88](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/StellaDS.cpp#L85-L88), [StellaDS.cpp:548–570](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/StellaDS.cpp#L548-L570), [StellaDS.cpp:2007–2064](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/StellaDS.cpp#L2007-L2064), [StellaDS.cpp:2134–2139](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/StellaDS.cpp#L2134-L2139), [emusoundfifo.c:12–83](https://github.com/sknauth/StellaDS/blob/f8883d3/arm7/source/emusoundfifo.c#L12-L83).

## 5. GameYob

- `mgr_pause()` and `mgr_unpause()` only toggle `emulationPaused`; `mgr_runFrame()` returns early when paused. The normal input path pauses when opening a single-screen menu or using the pause-menu action. The ordinary dual-screen menu can be opened without pausing. `closeMenu()` unconditionally unpauses.
- `SoundEngine::mute()` redirects that engine to dummy shared data and sets `muted`; `unmute()` restores the actual shared-data pointer. This is not the same mechanism as the global hardware channel mute functions `muteSND()` / `unmuteSND()`, which send FIFO commands. ARM7 clears the four channel volumes for mute and restores eligible volumes for unmute; the background hum is intentionally left alone.
- Audio timing can synchronize against shared cycle counters. `synchronizeSound()` may wait for ARM7 and abort that wait when the ARM7 scaling DMA path is active. Do not introduce a blocking UI operation into this synchronization path or independently reassign ARM7 DMA.
- Lid sleep is an especially useful reference: ARM7 notifies ARM9, saves interrupt and power state, changes sound bias, sleeps, restores state and sends a wake notification. ARM9 remembers scaling, sound-disabled state and whether the emulator was already paused; wake only unpauses if it was not paused before sleep. This is evidence of state preservation, not proof of a race-free protocol (no explicit acknowledgement was established in reviewed handler).
- Adapter candidate: use the native manager and audio mechanisms, but distinguish per-engine routing, user audio setting and physical mute. Preserve preexisting pause across nested menus; audit existing unconditional closeMenu unpause behavior and exact sound-mute call sites before implementation.

Evidence: [gbmanager.cpp:66–75](https://github.com/sknauth/GameYob/blob/45599fb/platform/common/gbmanager.cpp#L66-L75), [gbmanager.cpp:178–185](https://github.com/sknauth/GameYob/blob/45599fb/platform/common/gbmanager.cpp#L178-L185), [gbmanager.cpp:368–380](https://github.com/sknauth/GameYob/blob/45599fb/platform/common/gbmanager.cpp#L368-L380), [menu.cpp:515–535](https://github.com/sknauth/GameYob/blob/45599fb/platform/common/menu.cpp#L515-L535), [dssoundengine.cpp:80–123](https://github.com/sknauth/GameYob/blob/45599fb/platform/ds/arm9/source/dssoundengine.cpp#L80-L123), [dssoundengine.cpp:510–539](https://github.com/sknauth/GameYob/blob/45599fb/platform/ds/arm9/source/dssoundengine.cpp#L510-L539), [dssoundengine.cpp:613–619](https://github.com/sknauth/GameYob/blob/45599fb/platform/ds/arm9/source/dssoundengine.cpp#L613-L619), [ARM7 sound.c:178–241](https://github.com/sknauth/GameYob/blob/45599fb/platform/ds/arm7/source/sound.c#L178-L241), [ARM9 main.cpp:31–57](https://github.com/sknauth/GameYob/blob/45599fb/platform/ds/arm9/source/main.cpp#L31-L57), [ARM7 main.c:75–140](https://github.com/sknauth/GameYob/blob/45599fb/platform/ds/arm7/source/main.c#L75-L140).

## 6. S8DS and NitroGrafx

- Both use the same pinned NDS_Shared revision. `openMenu()` sets `pauseEmulation` and calls `soundSetMuteGUI()` only if `AUTOPAUSE_EMULATION` is set. `exitUI()` clears pause unconditionally and recalculates mute. The auto-pause option can change during menu operation.
- Their ARM9 main loops skip `run()` while paused. Both use a Maxmod stereo stream, automatic filling and MM_TIMER0. The native assembly `soundSetMuteGUI()` sets a GUI mute byte based on pause and emulated power state. `soundRender()` checks combined mute state and branches to `silenceMix` when nonzero. S8DS also has `soundSetMuteGame()` and an independent game mute byte.
- Native audio mixing differs (S8DS supports different sound-chip combinations; NitroGrafx includes PSG and CD audio). Preserve native mixing and power-off semantics. Do not replace native GUI mute with a blind global unmute.
- Both Main.c files contain an inactivity sleep timer with `systemSleep()` commented out; this is not evidence that lid sleep is disabled. SDK-level lid handling is outside the reviewed application code.
- Adapter candidate: reuse shared pause/mute logic via a small wrapper, preserve optional live native menu semantics and avoid unconditional resume when a parent pause remains active. Investigate CD audio resume and machine-specific sound flags on hardware.

Evidence: [NDS_Shared EmuMenu.c:237–288](https://github.com/FluBBaOfWard/NDS_Shared/blob/e598397/EmuMenu.c#L237-L288), [EmuMenu.c:779–787](https://github.com/FluBBaOfWard/NDS_Shared/blob/e598397/EmuMenu.c#L779-L787), [S8DS Main.c:97–110](https://github.com/sknauth/S8DS/blob/2a986f7/source/Main.c#L97-L110), [Main.c:141–148](https://github.com/sknauth/S8DS/blob/2a986f7/source/Main.c#L141-L148), [Main.c:221–253](https://github.com/sknauth/S8DS/blob/2a986f7/source/Main.c#L221-L253), [Sound.s:139–165](https://github.com/sknauth/S8DS/blob/2a986f7/source/Sound.s#L139-L165), [NitroGrafx Main.c:85–99](https://github.com/sknauth/NitroGrafx/blob/38efdbb/source/Main.c#L85-L99), [Main.c:122–129](https://github.com/sknauth/NitroGrafx/blob/38efdbb/source/Main.c#L122-L129), [Main.c:210–242](https://github.com/sknauth/NitroGrafx/blob/38efdbb/source/Main.c#L210-L242), [Sound.s:65–88](https://github.com/sknauth/NitroGrafx/blob/38efdbb/source/Sound.s#L65-L88).

## 7. NesDS

- ARM7 renders NES APU channels and selected expansion audio. `soundinterrupt()` alternates buffer halves and mixes the next block. Timer 1 is installed as the sound interrupt. The active `readAPU()` path consumes register writes via FIFO_USER_07; an alternative shared-memory queue exists but is not the active branch.
- FIFO_USER_08 handles APU pause, unpause, APU reset and sound reset. Pause sets `APU_paused` and zeroes the buffer; unpause clears the flag. Reset has distinct semantics and must not be used as ordinary resume. The function named `lidinterrupt()` restarts sound, but the explicit IRQ_LID registration is commented out.
- ARM9 calls `do_menu()` and subsequently `play()` under the normal NiFi condition. Menu visibility is therefore not a general guest pause gate. The ARM7 pause handlers alone do not prove a complete menu pause implementation. Full call-site tracing, pending register writes, PCM handling, timing and NiFi behavior remain open.
- Adapter candidate: establish a safe ARM9 guest-frame gate, then coordinate native ARM7 pause/unpause commands with the existing register-write protocol. Do not allocate a new FIFO channel, replace APU state or assume a synchronous acknowledgement. Test existing commands and FIFO ordering before selecting an implementation.

Evidence: [arm7main.c:131–228](https://github.com/sknauth/NesDS/blob/73b881b/arm7/source/arm7main.c#L131-L228), [arm7main.c:286–305](https://github.com/sknauth/NesDS/blob/73b881b/arm7/source/arm7main.c#L286-L305), [arm7main.c:347–421](https://github.com/sknauth/NesDS/blob/73b881b/arm7/source/arm7main.c#L347-L421), [arm9main.c:205–226](https://github.com/sknauth/NesDS/blob/73b881b/arm9/source/arm9main.c#L205-L226), [misc.c:53](https://github.com/sknauth/NesDS/blob/73b881b/arm9/source/misc.c#L53).

## 8. Proposed frontend policy

Keep audio and guest execution owned by the emulator. Provide an adapter-level pause lifecycle, with explicit ownership of each pause reason (e.g. quick menu, native dialog, state operation, sleep). These are conceptual states, not chosen API names. A quick menu may request a pause; native live menus should retain their existing policy unless the user chooses otherwise. Enter and leave at an emulator-defined safe boundary. On entry, record existing state, coordinate guest and audio pause, then hand over display and input. On exit, restore presentation and suppress held menu inputs; release only the pause reason owned by the closing menu. Resume only if no other reason remains and the guest was previously running. Restore native audio policy, not unconditional volume or timer state. Exact ordering and failure recovery are adapter-specific and must be validated. No universal register writes, new ARM7 firmware, FIFO allocation, DMA channel, timer or VRAM reservation are proposed.

| ID | Proposed requirement |
| --- | --- |
| AUDIO-001 | Keep native audio implementation and resource ownership. |
| AUDIO-002 | Distinguish guest pause, audio mute, audio generation and system sleep. |
| AUDIO-003 | Preserve prior user sound settings and native power state. |
| AUDIO-004 | Coordinate guest and audio pause/resume through emulator adapters at safe boundaries. |
| AUDIO-005 | Preserve preexisting pause and support nested pause reasons. |
| AUDIO-006 | Avoid resetting sound-chip state or discarding pending audio commands without native justification. |
| AUDIO-007 | Avoid blocking or new allocations in timing-critical interrupt/audio paths. |
| AUDIO-008 | Coordinate display, input and sleep/wake restoration; do not enable top backlight in Macro mode. |
| AUDIO-009 | Handle partial transition failures without blindly resuming or unmuting. |
| AUDIO-010 | Validate audio artifacts, timing, stability and native functionality on hardware. |

## 9. Hardware validation plan

First establish an unmodified build/hardware baseline for each reference revision. Compare baseline and modified build under identical ROM, settings, DS/DSi mode and audio output conditions. Do not treat any listed expected behavior as an observed result.

| Scenario | Expected validation |
| --- | --- |
| Open/close quick menu repeatedly during sustained sound | No unexpected click, stuck note, stale samples, underrun or lost sound relative to baseline; guest pause semantics correct |
| Open menu with audio disabled | Audio stays disabled after resume |
| Quick menu -> native menu -> return | No premature guest resume or unmute; display and inputs restored |
| Long pause and resume; PAL/NTSC and fast-forward | No excessive catch-up, timing drift or unintended speed change |
| Load/save/reset while paused | Native guards preserved; no stale audio, incorrect resume or state corruption |
| GameYob scaled/unscaled; NesDS expansion audio; NitroGrafx CD audio | Native synchronization and audio features preserved |
| Sleep/wake while running or paused, if supported | Preserve prior pause and audio settings, no unwanted backlight changes; test on appropriate intact hardware as well as Macro hardware |
| Exit to launcher from paused menu | Native shutdown works; no hung callbacks or sound leakage |

Record build revision, mode, native settings, tested media, results and any regressions. Use a stock device for lid/dual-screen comparisons where possible; actual Macro lid-sensor and resistor behavior are not inferred from source.

## 10. Remaining work

Full SDK ARM7 sleep implementation, complete NesDS pause command call-site tracing and synchronization, GameYob hardware mute call sites, timer/IRQ behavior after pauses, and audible effects are not yet established. No third-party code has been imported, no libmacro API or license chosen, and no repositories modified. AP09 will address configuration ownership and persistence.
