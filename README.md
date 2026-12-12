# NDSi Macro

An experimental open-source development project focused on a consistent retro-emulation experience on the Nintendo DSi and DSi XL, particularly devices converted to a single-screen Macro configuration.

## Motivation

Existing native DS/DSi emulators can provide excellent performance, but their menus, button mappings, hotkeys and single-screen support vary considerably. TWiLight Menu++ provides a common launcher, but does not generally unify the in-game experience.

This project explores a shared native frontend library (working name: `libmacro`) that can be integrated into existing emulators while preserving their platform-specific emulation optimizations.

The project is also a learning environment for embedded programming and AI-assisted software development.

## Goals

- Consistent controls, hotkeys and in-game menus across supported emulators.
- Full single-screen usability, including virtual keyboards where applicable.
- Seamless integration with TWiLight Menu++, including its Macro Mode setting as a default, direct content launch and return to the launcher where supported.
- Continued support for standalone operation and normal dual-screen devices.
- Preserve native emulation performance and avoid unnecessary changes to emulation cores.
- Develop a native KC85/3 and KC85/4 emulator (working name: `KC85DS`) using the shared frontend.

## Initial reference emulators

| Emulator | System | Upstream |
| --- | --- | --- |
| GimliDS | Commodore 64 | [wavemotion-dave/GimliDS](https://github.com/wavemotion-dave/GimliDS) |
| StellaDS | Atari 2600 | [wavemotion-dave/StellaDS](https://github.com/wavemotion-dave/StellaDS) |
| To be selected | TBD | A different upstream author is required |

The third reference implementation is intended to expose architectural differences early and prevent the library from becoming specific to a single author's codebase. The initial selection is not yet complete.

## Status

Planning and discovery. No implementation or toolchain has been selected and validated yet. The initial task is to inventory candidate emulators and study their architecture, licensing and usability.

See [ROADMAP.md](ROADMAP.md) for milestones and [AGENTS.md](AGENTS.md) for development guidelines.

## Licensing

The project license has not yet been selected. Upstream code remains subject to its respective license. Verify license compatibility before copying, combining or distributing third-party code. The goal is open-source development; no new license grant is asserted by this document.
