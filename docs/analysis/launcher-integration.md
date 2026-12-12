# AP11 – Launcher Integration

Status: preliminary static source analysis; review required. No implementation or hardware tests performed.

## Scope and baseline

This analysis uses the same pinned emulator revisions as AP01–AP10 and TWiLight Menu++ v27.25.1 (the reference installation). The installed Virtual Console add-on configuration and the exact SDK versions of the binaries on the reference SD card have not been independently verified. Source observations are not proof of behavior of those binaries.

## Native startup and exit paths

| Emulator | Revision | Startup with ROM argument | Startup without ROM | Native exit |
| --- | --- | --- | --- | --- |
| GimliDS | 6673889 | Extracts filename and changes directory; full automatic loading not implemented in the reviewed argument path | Starts C64 with native keyboard/media UI | Main menu calls `exit(0)` |
| StellaDS | f8883d3 | `dsLoadGame(argv[1])` | Native menu; attempts `/roms/a2600` | Quit state ends main loop, `dsFreeEmu()`, return from main |
| GameYob | 45599fb | `mgr_loadRom(argv[1])` | Native file chooser | `returnToLauncherFunc()` calls `system_cleanup()` then `exit(0)` |
| S8DS | 2a986f7 | `loadGame(argv[1])` | Native GUI | NDS_Shared `exitEmulator()`; enabled when argc > 1 |
| NesDS | 73b881b | `bootext()` / `readFrontend()` split path and load ROM | Native ROM menu | ARM7 `sys_exit()` calls loader bootstub; L+R+Down+B and power callback |
| NitroGrafx | 38efdbb | `loadGame(argv[1])` (HuCard loader) | Native GUI | NDS_Shared `exitEmulator()`; enabled when argc > 1 |

### GimliDS

`Frodo::ArgvReceived()` copies the ROM path into a fixed-size buffer, separates its filename, changes the working directory and stores the name in `cmd_line_file`. The comment explicitly leaves automatic media loading as future work. `ReadyToRun()` constructs the C64 and invokes the native emulation loop. The reviewed argument path does not mount or execute a game. Path bounds and `chdir()` failures need handling before exposing this path to a common launcher. The menu quit action invokes `exit(0)` directly, not the normal C++ object destruction path in `main()`.

Native media workflows provide useful integration points: CRT and PRG loading have different reset/delayed-load sequences, and disk mounting optionally feeds `LOAD"*",8,1` followed by `RUN` into the keyboard buffer. Do not equate mounting a disk with automatically executing a specific program. Reuse those native sequences after establishing a safe startup point; retain a manual media selection fallback.

Sources: [main.cpp, 135–218](https://github.com/sknauth/GimliDS/blob/6673889/arm9/source/main.cpp#L135-L218), [Display.cpp, 845–924](https://github.com/sknauth/GimliDS/blob/6673889/arm9/source/Display.cpp#L845-L924), [mainmenu.cpp, 185–190](https://github.com/sknauth/GimliDS/blob/6673889/arm9/source/mainmenu.cpp#L185-L190).

### StellaDS

The main function initializes FAT, config, favorites, timers, sound and the native UI before loading `argv[1]`. It sets `STELLADS_PLAYINIT` and calls `dsLoadGame()` without checking its return value in this startup path. The file loader opens the supplied filename and initializes cartridge state. Failure behavior and save paths for full device-prefixed filenames need verification. On normal quit the main loop ends and `dsFreeEmu()` stops TIMER2 and deletes the console. Preserve native SaveKey handling and check pending EEPROM writes before exiting (AP10).

Sources: [main.cpp, 25–78](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/main.cpp#L25-L78), [StellaDS.cpp, 499–548](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/StellaDS.cpp#L499-L548), [main loop](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/StellaDS.cpp#L1346), [SaveKey writes](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/StellaDS.cpp#L1864-L1876).

### GameYob

The DS main function loads an argument or invokes the file chooser. Its menu distinguishes Exit (return to internal ROM chooser), Suspend (save special state and return to chooser) and Quit to Launcher. The latter invokes `system_cleanup()` which calls `mgr_save()` and `mgr_exit()`. The former saves active Game Boy instances and the latter unloads the ROM and frees objects. This is a useful lifecycle reference, not a guarantee of successful writes or bootstub execution.

Sources: [main.cpp, 108–124](https://github.com/sknauth/GameYob/blob/45599fb/platform/ds/arm9/source/main.cpp#L108-L124), [menu.cpp, 94–146](https://github.com/sknauth/GameYob/blob/45599fb/platform/common/menu.cpp#L94-L146), [inputhelper.cpp, 412–415](https://github.com/sknauth/GameYob/blob/45599fb/platform/ds/arm9/source/inputhelper.cpp#L412-L415), [gbmanager.cpp, 290–295](https://github.com/sknauth/GameYob/blob/45599fb/platform/common/gbmanager.cpp#L290-L295), [gbmanager.cpp, 457–467](https://github.com/sknauth/GameYob/blob/45599fb/platform/common/gbmanager.cpp#L457-L467).

### S8DS and NitroGrafx

Both set `enableExit` when `argc > 1`; their native File menus omit the quit entry otherwise. NDS_Shared checks the flag before `exit(0)`. This is a heuristic based on arguments, not detection of a valid bootstub or launcher identity. Both invoke the native game loader directly from startup; its bool convention is false on success. NitroGrafx's direct loader is for HuCard content; CD-ROM loading has a separate native path. Native menu entry may save NVRAM according to configuration, but the shared exit function does not itself flush all pending data. Preserve existing settings and evaluate explicit exit-time persistence.

Sources: [S8DS Main.c, 55–110](https://github.com/sknauth/S8DS/blob/2a986f7/source/Main.c#L55-L110), [S8DS FileHandling.c, 218–266](https://github.com/sknauth/S8DS/blob/2a986f7/source/FileHandling.c#L218-L266), [S8DS Gui.c, 287](https://github.com/sknauth/S8DS/blob/2a986f7/source/Gui.c#L287), [NitroGrafx Main.c, 55–116](https://github.com/sknauth/NitroGrafx/blob/38efdbb/source/Main.c#L55-L116), [NitroGrafx FileHandling.c, 188–215](https://github.com/sknauth/NitroGrafx/blob/38efdbb/source/FileHandling.c#L188-L215), [NitroGrafx Gui.c, 148](https://github.com/sknauth/NitroGrafx/blob/38efdbb/source/Gui.c#L148), [NDS_Shared EmuMenu.c, 739–743](https://github.com/FluBBaOfWard/NDS_Shared/blob/e598397/EmuMenu.c#L739-L743), [menu open/close](https://github.com/FluBBaOfWard/NDS_Shared/blob/e598397/EmuMenu.c#L237-L288).

### NesDS – native quit chord confirmed

`readFrontend()` splits argv[1] into directory and filename, changes directory and returns to `bootext()` for ROM loading. Its ARM7 main initializes the audio subsystem through `nesmain()` (which returns) and then polls the physical key register. Holding L+R+Down+B triggers `sys_exit()`. The ARM7 also installs `sys_exit()` as its power-button callback. The code checks the bootstub signature at `0x02ff4000` and uses the ARM7 reboot function. It attempts hardware power management if the reboot pointer is missing, but then still calls the pointer if execution continues. No coordinated ARM9 save/cleanup handshake is visible in this path. This explains the previously observed chord without assuming nds-bootstrap is responsible. It is an important regression and data-integrity concern; route normal quit requests through safe ARM9 lifecycle handling rather than invoking a raw reset. Actual binary correspondence and failure behavior need tests.

Sources: [romloader_frontend.c](https://github.com/sknauth/NesDS/blob/73b881b/arm9/source/romloader_frontend.c#L34-L47), [romloader.c, 525–554](https://github.com/sknauth/NesDS/blob/73b881b/arm9/source/romloader.c#L525-L554), [ARM7 arm7.c, 18–77](https://github.com/sknauth/NesDS/blob/73b881b/arm7/source/arm7.c#L18-L77), [ARM7 nesmain()](https://github.com/sknauth/NesDS/blob/73b881b/arm7/source/arm7main.c#L400-L421).

## TWiLight Menu++ v27.25.1: extension-based launchers

The pinned tag provides `/_nds/TWiLightMenu/extras/config.<ext>.ini` launcher definitions. The loader scans the extras directory of the device from which TWiLight runs, parses the definitions, and lists recognized non-NDS file extensions if their configured executable is available. The first accepted configuration for an extension wins. Standard NDS applications and .argv files use their own handling.

The DSi/Flashcard Virtual Console source package defines:

| Extension | Executable | Handler |
| --- | --- | --- |
| a26 | StellaDS.nds | direct |
| gb / gbc | gameyob.nds (gb verified; gbc definition not individually opened) | direct for gb |
| nes | nesds.nds | direct |
| sms / gg | S8DS.nds | direct |
| pce | NitroGrafx.nds | pce |

The `pce` configuration comment describes a RAM/bootstrap path, but the actual `planPce()` implementation in this tag calls `finishDirectPlan()`. Treat the implementation as the source of truth for the reviewed path. No stock d64/prg/crt configuration or GimliDS entry was found in the tag's DSi/Flashcard Virtual Console config listing. The user's installed pack may differ; inspect the SD card before changing anything.

The default `ARG` is `%PATH%`. The planner appends .argv prefix arguments, configured EXTRA_ARGS, then the expanded ARG. Thus ROM at argv[1] is the ordinary simple case, not a universal contract. Direct launch can also set CPU/VRAM boost, DS mode and required data directories. `runLaunch()` constructs argv and calls the native loader or a bootstrap route where required by the launch plan.

Sources: [customLaunchers.h](https://github.com/DS-Homebrew/TWiLightMenu/blob/v27.25.1/universal/include/common/customLaunchers.h#L1-L39), [customLaunchers.cpp, 348–399](https://github.com/DS-Homebrew/TWiLightMenu/blob/v27.25.1/universal/source/common/customLaunchers.cpp#L348-L399), [launchPlanner.cpp, 172–228](https://github.com/DS-Homebrew/TWiLightMenu/blob/v27.25.1/universal/source/launch/launchPlanner.cpp#L172-L228), [planPce()](https://github.com/DS-Homebrew/TWiLightMenu/blob/v27.25.1/universal/source/launch/launchPlanner.cpp#L302-L309), [launchExecutor.cpp, 243–295](https://github.com/DS-Homebrew/TWiLightMenu/blob/v27.25.1/universal/source/launch/launchExecutor.cpp#L243-L295), [DSi/Flashcard extension configs](https://github.com/DS-Homebrew/TWiLightMenu/tree/v27.25.1/7zfile/Virtual%20Console%20%28DSi%20or%20Flashcard%29/_nds/TWiLightMenu/extras).

### Proposed side-by-side test deployment (not implemented)

Keep the original emulator binaries and their settings. Deploy a separately named test binary, for example `/_nds/TWiLightMenu/emulators/GimliDS-macro.nds`. After native media startup is implemented, test a new `config.d64.ini` on a backup SD card:

```ini
[LAUNCHER]
HANDLER=direct
LAUNCHER_PATH=/_nds/TWiLightMenu/emulators/GimliDS-macro.nds
ARG=%PATH%
BOOST_CPU=1
DS_MODE=0
ICON=unk
```

This is a candidate config based on the verified schema, not a tested installation. `DS_MODE=0` avoids requesting a switch to DS mode; it does not by itself guarantee DSi mode. Do not overwrite any existing definition without recording it and backing it up. Other media types need separate definitions and behavior decisions. Direct binary launch without arguments remains a supported test scenario. No TWiLight source patch appears necessary for this first integration.

## Return to loader and SDK boundary

DS homebrew does not return to a resident operating-system process. A compatible loader installs a small reboot routine and loader data (bootstub) in reserved memory. A supported SDK exit path can use that data to restart the loader. TWiLight's `runNdsFile()` calls `installBootStub()` unless built with `_NO_BOOTSTUB_`; the function copies the stub and loader, configures storage and mode, relocates reboot pointers and flushes caches. This is positive evidence for the normal direct-launch path, not proof for every launch environment. The default bootloader data refers to BOOT.NDS; verify the root boot file and actual destination on the reference hardware. A missing or incompatible bootstub can produce a different outcome, including power-off or system-menu return. Do not hardcode a bootstub address, reset sequence, or target across SDKs and execution modes. Preserve reserved memory and use the SDK-supported exit mechanism where possible.

Sources: [TWiLight nds_loader_arm9.c, 434–494](https://github.com/DS-Homebrew/TWiLightMenu/blob/v27.25.1/universal/source/nds_loader/nds_loader_arm9.c#L434-L494), [installBootStub()](https://github.com/DS-Homebrew/TWiLightMenu/blob/v27.25.1/universal/source/nds_loader/nds_loader_arm9.c#L516-L545), [BlocksDS exit protocol](https://blocksds.skylyrac.net/docs/internal/exit_to_loader/), [BlocksDS libc documentation](https://blocksds.skylyrac.net/docs/guides/libc/).

The nds-bootstrap controls documentation also lists L+R+Down+B as a return-to-loader chord. This does not imply that the bootstrap implementation handles it in a directly launched native emulator. NesDS has its own verified implementation. [nds-bootstrap controls](https://wiki.ds-homebrew.com/nds-bootstrap/controls).

## Proposed common lifecycle

- Capture launch context after SDK and filesystem initialization: executable path, optional ROM argument, actual DS/DSi mode, mounted devices, effective Macro setting (AP09).
- Validate input paths and lengths; preserve device prefix and original working directory; handle paths containing spaces as one argument. Do not infer launcher identity solely from argc or an available settings file.
- Delegate media loading and native error handling to the emulator. Fall back to its native chooser or a visible bottom-screen error on failure.
- Use AP05 input filtering and AP08 pause reasons for quit requests. Apply the configurable quit-confirmation policy described below. Suppress further game input while an accepted quit is pending.
- Reach a safe ARM9 execution boundary; coordinate audio and ARM7; complete or reject outstanding writes; preserve the user's native autosave choices and report errors before terminating. Do not force a snapshot on every quit.
- Delegate cleanup and SDK exit to the emulator adapter. Do not stop interrupts needed for pending filesystem/IPC completion prematurely. Keep Macro display policy effective until handoff; avoid a blind upper-backlight enable.
- Offer Quit to Launcher only when supported by the tested environment; otherwise use a clearly described native exit or return-to-ROM-chooser action. An exit function can be non-returning, so hardware validation is necessary.

### Configurable quit confirmation

Quit confirmation must be configurable globally for all integrated emulators. The owner clarified during AP12 review that there must be no per-emulator override or dedicated configuration UI for this preference. The common policy applies to normal Quit to Launcher requests from the Quick Menu and shared hotkeys. Native quit paths should honor the same policy when integrated; avoid duplicate confirmation dialogs. Hardware emergency shutdown is outside this UI policy.

Proposed extension to the AP09 libmacro configuration (key names and default remain provisional):

```ini
[global]
confirm_quit=on
```

The global value accepts `on` or `off` and is read from the optional shared libmacro configuration file at startup. Manual editing is sufficient; no per-emulator setting is required. The proposed built-in default is `on`. TWiLight's Macro setting is not a source of quit-confirmation policy.

With confirmation enabled, show a cancellable confirmation on the active display before committing to shutdown. On cancellation, restore the previous pause, audio and input state. With confirmation disabled, proceed directly to the same coordinated shutdown sequence. Disabling confirmation must never bypass pending-write checks, native cleanup, or error reporting. Write failures remain a separate decision and must not silently cause exit. Keep native menus usable until their quit actions can be integrated safely.

## Proposed requirements

| ID | Requirement |
| --- | --- |
| LAUNCH-001 | Support native direct media launch and standalone launch. |
| LAUNCH-002 | Preserve argument boundaries, device prefixes and working-directory semantics. |
| LAUNCH-003 | Validate missing, unsupported and malformed media paths. |
| LAUNCH-004 | Preserve native media initialization and compatibility settings. |
| LAUNCH-005 | Use extension-based TWiLight configuration where supported; avoid launcher source patches initially. |
| LAUNCH-006 | Distinguish application exit, internal ROM chooser and launcher restart. |
| LAUNCH-007 | Coordinate quit with native cleanup and pending persistent writes. |
| LAUNCH-008 | Respect SDK/bootstub ownership and actual execution mode. |
| LAUNCH-009 | Maintain Macro display and input policy through startup and exit. |
| LAUNCH-010 | Validate return destination and failure cases on real hardware. |
| LAUNCH-011 | Make normal quit confirmation configurable globally through libmacro only, with no per-emulator overrides or configuration UI; preserve safe shutdown regardless of confirmation policy. |

## Test plan and open issues

1. Establish reproducible unmodified builds for both SDK families and record SDK versions, executable hashes and launch mode. Inspect actual add-on configs and the root BOOT.NDS on the reference SD card.
2. Test direct binary launch with no arguments, direct ROM launch, paths containing spaces, long paths, missing ROM, unsupported extension, optional extra arguments, and filesystem mount failure. Verify correct native save and config paths and safe bounds.
3. For GimliDS, test CRT, PRG and D64 separately using the native startup sequences and confirm the exact desired disk autostart policy. Test launcher config only after the native ROM argument path works.
4. Test native menu quit and common quit from gameplay, menus, pause, autosave pending, EEPROM busy, mounted writable disk and missing/invalid bootstub. Use disposable copies of save data and media for failures; verify contents on the PC after exit.
5. Test actual return destination and mode on DSi XL Macro, then on intact dual-screen hardware and flashcard/DS mode where available. Record whether the upper backlight remains off and whether the launcher restores the prior selection. Do not assume return-to-selection from a successful restart.
6. Verify NesDS ARM7 reset path and safe replacement handshake, exact libnds runtime behavior for each selected toolchain, and compatibility of bootstub memory with native emulator allocations. Audit shutdown ordering and write error reporting before enabling shared quit hotkeys.

7. Test confirmation enabled and disabled from the common menu and hotkey, cancellation, consistent global policy across integrated emulators and missing configuration fallback, repeated key presses, native dialog duplication, and write failures with confirmation disabled. Verify that both accepted paths perform the same cleanup.

Configurable quit confirmation is a user requirement. The proposed configuration keys, default, deployment names, launcher file, launch lifecycle and remaining requirements are provisional. No repository was modified; no code was copied into libmacro; no build or physical hardware test was performed.
