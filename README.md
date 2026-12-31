# NDSi Macro

An experimental open-source development project focused on a consistent retro-emulation experience on the Nintendo DSi and DSi XL, particularly devices converted to a single-screen Macro configuration.

## Motivation

Existing native DS/DSi emulators can provide excellent performance, but their menus, button mappings, hotkeys and single-screen support vary considerably. TWiLight Menu++ provides a common launcher, but does not generally unify the in-game experience.

This project explores a shared native frontend library (working name: `libmacro`) that can be integrated into existing emulators while preserving their platform-specific emulation optimizations.

The project is also a learning environment for embedded programming and AI-assisted software development.

## Learning experiments

The [experiments](experiments/README.md) form an independent learning path from a first Nintendo DS homebrew program to a small emulator. Each planned experiment has its own build, a hands-on exercise and a hardware test, with single-screen Macro support wherever practical.

## Goals

- Consistent controls, hotkeys and in-game menus across supported emulators.
- Full single-screen usability, including virtual keyboards where applicable.
- Seamless integration with TWiLight Menu++, including its Macro Mode setting as a default, direct content launch and return to the launcher where supported.
- Continued support for standalone operation and normal dual-screen devices.
- Device-wide Macro Mode and configurable quit confirmation, without emulator-specific overrides.
- Preserve native emulation performance and avoid unnecessary changes to emulation cores.
- Develop a native KC85/3 and KC85/4 emulator (working name: `KC85DS`) using the shared frontend.

## Initial reference emulators

| Emulator | System | Upstream |
| --- | --- | --- |
| GimliDS | Commodore 64 | [wavemotion-dave/GimliDS](https://github.com/wavemotion-dave/GimliDS) |
| StellaDS | Atari 2600 | [wavemotion-dave/StellaDS](https://github.com/wavemotion-dave/StellaDS) |
| GameYob | Game Boy / Game Boy Color | [Stewmath/GameYob](https://github.com/Stewmath/GameYob) |
| S8DS | Sega 8-bit and other supported systems | [FluBBaOfWard/S8DS](https://github.com/FluBBaOfWard/S8DS) |
| NesDS | NES / Famicom | [DS-Homebrew/NesDS](https://github.com/DS-Homebrew/NesDS) |
| NitroGrafx | PC Engine / TurboGrafx-16 | [FluBBaOfWard/NitroGrafx](https://github.com/FluBBaOfWard/NitroGrafx) |

These six references cover independently authored native architectures, devkitARM/libnds and BlocksDS/Wonderful. GimliDS is the first implementation target; the other references inform the design and subsequent portability work. See the [inventory](docs/emulators/inventory.md) for observations of installed binaries and the [pinned source baseline](docs/analysis/baseline.md) for the actual source revisions, build requirements and preliminary license findings. Tested binaries are not assumed to match those revisions.

## Architecture direction

Each emulator remains an independent native application, retaining its core, ARM7 firmware, rendering, audio, timing, menus and persistence formats. `libmacro` supplies the shared policy, Quick Menu and dialog. GimliDS retains hardware access and native operations. The Quick Menu uses emulator capabilities and current state to determine which actions are available.

Macro Mode and normal quit confirmation are device-wide preferences for all integrated emulators. Macro Mode uses a global libmacro override when explicitly set, otherwise the read-only TWiLight Menu++ preference, then a built-in fallback. Quit confirmation uses `confirm_quit=on/off` in the global libmacro configuration and defaults to off. The [M4a integration](docs/emulators/m4a-global-settings.md) edits both preferences in Global Settings, with explicit saving and application on next launch. To edit either preference, open **Quick Menu → X:OPTIONS → Global Settings**. Existing INI files remain compatible; routine changes no longer require hand editing. All normal quit entry points use the same safe shutdown. In [M4c](docs/emulators/m4c-dialog-and-quit.md), native and Quick Menu Quit honor Confirm Quit; the held two-second shortcut skips only the confirmation. The [M4b integration](docs/emulators/m4b-color-themes.md) adds a device-wide Color Theme setting for shared menus and dialogs, with DSi XL-inspired presets and High Contrast. Blue remains the default.

Each emulator fork keeps an upstream-only default branch. The project keeps its integration work on separate branches and uses version-controlled regression tests to check updates. See the [integration and verification workflow](docs/emulators/integration-workflow.md) for branch policy and reproducible build and test commands.

## Status

The initial comparative static source analysis (AP01–AP12) is documented in the [common architecture proposal](docs/analysis/common-architecture.md). GimliDS has a pinned [unmodified build and DSi XL Macro baseline](docs/emulators/gimlids.md). The project owner reported nine of nine revision 2 hardware regressions passed for [M2a](docs/emulators/gimlids-m2.md) and confirmed return to TWiLight Menu++ in the initial run. [M2b](docs/emulators/gimlids-m2b.md#hardware-validation) is complete with 14 of 15 checks passed in the original hardware run. Fast Drive D64 readback passed in the follow-up, while True Drive persistence remains open. [M3a](docs/emulators/gimlids-m3a.md#hardware-acceptance) is complete after 17 of 17 reported checks passed on DSi XL Macro and the architecture review was accepted. Use the [hardware regression suite](docs/testing/hardware-regression.md) for future device runs.

[M3b](docs/emulators/gimlids-m3b.md#hardware-acceptance) is complete after the project owner accepted the shared Quick Menu and dialog on Nintendo DSi XL Macro. The owner perceived no negative performance impact during the run. Intact dual-screen validation and deliberately induced storage write failures remain open.

[M3c](docs/emulators/gimlids-m3c.md#hardware-acceptance) is complete for the accepted Nintendo DSi XL Macro scope. Four native-action checks and the M3b regression checklist passed. Snapshot error handling (`HWR-GIM-16`) and intact dual-screen validation remain open. Native `.gss` saves still write directly to the target file.

[M3d.1 — StellaDS integration](ROADMAP.md#m3d1--stellads-integration) is complete for Nintendo DSi XL Macro. The [unmodified baseline](docs/emulators/stellads.md#hardware-acceptance) and [M3d.1a Macro Mode and Quick Menu](docs/emulators/stellads-m3d1a.md#focused-hardware-regression) passed their agreed Macro checks, including direct ROM launch via TWiLight Menu++ in M3d.1a. [Deferred validation](docs/emulators/stellads-m3d1a.md#remaining-validation) remains open.

[M3d.1b — Unified Quit Lifecycle](docs/emulators/stellads-m3d1b.md) is complete for Nintendo DSi XL Macro after all agreed hardware checks passed and the project owner accepted the joint review. SaveKey write status and persistence remain deferred.

[M3d.1c — Native Actions](docs/emulators/stellads-m3d1c.md) is complete after the project owner accepted the corrected candidate and joint review. The [Nintendo DSi XL Macro hardware checklist](docs/emulators/stellads-m3d1c.md#hardware-acceptance) passed, including both Beamrider retests. The 56-byte stack margin on the reviewed snapshot creation path is a known maintenance constraint. The [linked ARM9 stack-budget check](docs/emulators/integration-workflow.md#stellads-arm9-stack-budget) is required for future StellaDS project builds.

[M3d.2a — GameYob Native Baseline](docs/emulators/gameyob.md) is complete for Nintendo DSi XL Macro. The project owner accepted [v0.5-hotfix `ed65554`](docs/emulators/gameyob.md#final-m3d2a-joint-review) after all agreed GB and GBC checks passed, including both SRAM modes, native Quit and ROM reload. The previous menu audio loop was not observed. [M3d.2b — Macro Mode and Resume Quick Menu](docs/emulators/gameyob-m3d2b.md) is complete for Nintendo DSi XL Macro after hardware acceptance and final joint approval. [M3d.2c — Unified Quit, Save State and Load State](docs/emulators/gameyob-m3d2c.md#final-architecture-and-code-review) is complete for Nintendo DSi XL Macro after hardware acceptance and final joint approval. [M3d.2d — Reset and Emulator Menu](docs/emulators/gameyob-m3d2d.md#hardware-acceptance) passed all agreed Nintendo DSi XL Macro hardware tests. [M3d.2d and overall M3d are complete](docs/emulators/m3d-joint-review.md) for the accepted Macro scope after final joint approval. Intact dual-screen validation, upper-backlight verification and binary redistribution prerequisites remain open.

[M4a — Global Settings](docs/emulators/m4a-global-settings.md#hardware-acceptance-checklist) is complete. The project owner reported that all agreed hardware tests passed on GimliDS, StellaDS and GameYob. [M4a2 — Quick Menu navigation refinement](docs/emulators/m4a2-quick-menu-navigation.md#hardware-acceptance) is also complete following the owner's successful hardware test. X opens Options for Global Settings and Emulator Menu; B returns to the primary Quick Menu.

[M4b — Shared color themes](docs/emulators/m4b-color-themes.md#hardware-acceptance) is complete. Two [pre-existing native GameYob display issues](docs/emulators/gameyob-native-display-investigation.md) were reproduced on the unmodified baseline and are deferred. GameYob redistribution restrictions remain in effect.

[M4c — Dialog and Quit behavior refinement](docs/emulators/m4c-dialog-and-quit.md#hardware-acceptance) is complete after the owner reported that all hardware tests passed on GimliDS, StellaDS and GameYob. Quick Menu snapshots run immediately and show a result dismissible with A or B.

Run the [libmacro host regressions](docs/emulators/gimlids-m3b.md#host-verification) with `python3 tests/gimlids-m2b/run.py ../GimliDS --libmacro libmacro`. Omit `--libmacro` for the [M2b checkout](docs/emulators/gimlids-m2b.md#host-regression-tests). The [M2a runner](docs/emulators/gimlids-m2.md#host-regression-tests) also supports the validated M2a revision.

See [ROADMAP.md](ROADMAP.md) for milestones and [AGENTS.md](AGENTS.md) for development guidelines.

## Licensing

[libmacro](libmacro/) is copyright 2026 Steffen Knauth and is available under the [MIT (Expat) license](libmacro/LICENSE), SPDX identifier `MIT`. The license applies to the independently developed libmacro code. Emulator forks, bundled dependencies and other project material retain their respective terms. Preserve upstream license notices and attribution when distributing a combined build.
