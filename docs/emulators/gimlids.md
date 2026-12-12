# GimliDS — Build and hardware baseline

Date: 2026-12-12. Milestone: M0. Status: unmodified build successful, two matching clean-build NDS hashes, initial physical-device functional baseline passed within the tested scope. SDK migration, exhaustive compatibility and quantitative performance validation remain open.

## 1. Source and environment

- Repository: [sknauth/GimliDS](https://github.com/sknauth/GimliDS), upstream [wavemotion-dave/GimliDS](https://github.com/wavemotion-dave/GimliDS).
- Source revision: `667388958406896e40b220f55541c26943eabb5c` (GimliDS 1.8a, version commit message: Version 1.8a with further SID improvements).
- Local branch: `main`, initially clean. No source or Makefile changes and no Git submodules.
- Build host: project owner's Linux development workstation, Docker, bind-mounted source at `/src`, host UID/GID, `HOME=/tmp`, sequential make.
- Native build entry: [root Makefile](https://github.com/sknauth/GimliDS/blob/6673889/Makefile), [ARM7 Makefile](https://github.com/sknauth/GimliDS/blob/6673889/arm7/Makefile), [ARM9 Makefile](https://github.com/sknauth/GimliDS/blob/6673889/arm9/Makefile).
- Dependencies: devkitARM, libnds, libfat, Maxmod, GNU Make, grit, binary conversion rules and ndstool. ARM7 and ARM9 are built separately and packaged together.

## 2. Toolchain comparison

| Package | Legacy (`20241104`) | Modern (`latest` at test time) |
| --- | --- | --- |
| devkitARM | r65-1 | r68-1 |
| libnds | 1.8.3-1 | 2.0.2-1 |
| libfat-nds | 1.1.5-1 | 2.1.0-4 |
| maxmod-nds | 1.0.15-1 | 2.1.0-2 |
| default-arm7 | 0.7.4-7 | 0.8.4-4 |
| calico | Not listed | 1.2.0-1 |
| grit | 0.9.2-1 | 0.10.0-1 |
| ndstool | 2.3.1-1 | 2.3.1-1 |

Modern image: `devkitpro/devkitarm@sha256:116afba8df8453961de2936ffab20dd441edf4d682856c1ec8b0e53d7ed0bbf5`.

Legacy image: `devkitpro/devkitarm@sha256:a998edf6b06416b5c053edbcd879abfa22b1b88e9cd3f267f5c4ee9fec71a93a`.

Package versions are taken from the owner's actual `dkp-pacman -Q` output. The modern image also reported GCC 16.1.0-1, binutils 2.46.0-1 and newlib 4.6.0.20260123-5. The corresponding legacy package versions were not captured in the filtered output. The exact upstream author's build environment is unknown.

### Modern build attempt

The unmodified build using the modern digest and `make -j1` failed while compiling `arm7/source/arm7main.c`. The compiler reported missing declarations for `inputGetAndSend`, `readUserSettings`, `irqInit`, `initClockIRQ`, `fifoInit`, `installSystemFIFO` and `setPowerButtonCB`, and an undefined `FIFO_MAXMOD`. ARM9 and NDS packaging were not reached. This demonstrates an incompatibility with the tested SDK, consistent with the [libnds 2.0 API changes](https://github.com/devkitPro/libnds/releases/tag/v2.0.0). It does not establish the full migration effort or whether a standard ARM7 replacement is sufficient.

### Legacy build and repeatability

Run in the existing GimliDS checkout at the pinned revision:

```bash
git status --short
git log -1 --oneline

docker run --rm \
  --user "$(id -u):$(id -g)" \
  -e HOME=/tmp \
  -v "$PWD:/src" \
  -w /src \
  devkitpro/devkitarm@sha256:a998edf6b06416b5c053edbcd879abfa22b1b88e9cd3f267f5c4ee9fec71a93a \
  sh -c 'make clean && make -j1'

sha256sum GimliDS.nds
```

The first successful clean build used the `20241104` tag, whose local RepoDigest was verified as the legacy digest above. The second successful clean build used that digest directly. Both compiled and linked ARM7 and ARM9 and packaged `GimliDS.nds`. The LTO wrapper warned about serial compilation of six LTRANS jobs; the build completed.

| Artifact | Approximate size from `ls -lh` |
| --- | --- |
| ARM7 ELF | 166 KiB |
| ARM9 ELF | 1.5 MiB |
| NDS | 879 KiB |

| Artifact | SHA256 |
| --- | --- |
| Upstream tracked `GimliDS.nds` | `55aaaa83fd6821349935c544101b12f3d279cd8605e767a2d24d0b48a17a78a3` |
| First clean build | `b1f5623875a9c40a01e5fd34b6ed7062733be0cb5a85a2ef08abb70181a5cccd` |
| Second clean build | `b1f5623875a9c40a01e5fd34b6ed7062733be0cb5a85a2ef08abb70181a5cccd` |

The two local NDS artifacts are bit-identical under the tested conditions. Neither matches the upstream tracked binary; no claim is made about the cause of the difference or repeatability across different hosts or build paths. ELF hashes were not captured.

The upstream NDS is tracked by Git and is overwritten by `make`. The owner preserved the locally built file with `cp GimliDS.nds GimliDS-baseline.nds`, then restored the tracked file with `git restore -- GimliDS.nds`. Both hashes were verified again. Final status showed only untracked `GimliDS-baseline.nds`; no source changes or commits were made in GimliDS.

## 3. Physical-device test setup

- Hardware: Nintendo DSi XL, single-screen Macro conversion.
- Launcher: TWiLight Menu++ v27.25.1 (inventory also records nds-bootstrap release v2.17.0; whether bootstrap was involved in this native launch was not established).
- GimliDS was manually installed as a standalone homebrew application in the SD-card root; it was not supplied by the owner's emulator pack.
- The owner removed the original GimliDS executable from the SD-card root, copied `GimliDS-baseline.nds` there, deleted the existing GimliDS configuration under `/data/`, and started the baseline binary through TWiLight Menu++.
- Tests therefore started with regenerated/default native configuration, not an existing configuration migration. No simultaneous side-by-side comparison or SD-card readback hash was reported.
- Results below are the owner's checklist and observations, not independently performed by the assistant. Test media titles, duration, precise timings and audio recordings were not recorded.

## 4. Functional test results

| Area | Test | Result |
| --- | --- | --- |
| Startup | Launch from TWiLight Menu++ | PASS |
| Startup | Intro and intro audio | PASS |
| Startup | C64 BASIC starts | PASS |
| Display/UI | LCD swap | PASS |
| Display/UI | Virtual C64 keyboard | PASS |
| Display/UI | Open and close main menu | PASS |
| Display/UI | Settings menus | PASS |
| Display/UI | File chooser | PASS |
| Emulation | Load and play CRT | PASS |
| Emulation | Load and execute PRG | PARTIAL — loading reported; execution not further tested |
| Emulation | Load and play D64 | PARTIAL — loading reported; gameplay not further tested |
| Emulation | Joystick control | PASS |
| Emulation | SID audio without noticeable disturbances | PASS — subjective |
| Emulation | Game speed and responsiveness | PASS — subjective |
| Emulation | L+R turbo | PASS |
| Persistence | Save settings | PASS |
| Persistence | Settings retained after restart | PASS |
| Persistence | Create save state | PASS |
| Persistence | Load state and restore correct game state | PASS — corresponding cartridge loaded first |
| Persistence | Write to a disposable D64 image | NOT TESTED |
| Exit | Quit through native menu | PASS |
| Exit | Return to TWiLight Menu++ | PASS |
| Exit | Start GimliDS again | PASS |

Summary: 20 passed, 2 partially tested, 1 not tested; no failure reported within the tested scope. Partial and untested items are not counted as passes. This establishes initial functional compatibility of the locally built binary on the owner's Macro hardware, not exhaustive equivalence to the upstream executable.

### Save-state observation

The owner observed that the corresponding cartridge must be loaded before loading its save state successfully. This is consistent with the native menu implementation: both save and load derive a `sav/` path with a `.gss` extension from `CartFilename` (preferred) or drive 0's current media path. The current media selection therefore determines which snapshot path the menu uses. See [mainmenu.cpp:236–292](https://github.com/sknauth/GimliDS/blob/6673889/arm9/source/mainmenu.cpp#L236-L292) and [AP10](../analysis/persistent-data.md). This is an observed native workflow, not evidence that the baseline build introduced a regression. The test does not establish cross-version snapshot compatibility or correct restoration with mismatched media.

For later common UI work, a save/load action must respect the native media context; a standalone snapshot browser or automatic media restoration is not assumed to exist.

## 5. Conclusion and remaining work

- Use the verified legacy digest as the initial GimliDS reference environment. Keep the modern image as a separate SDK migration candidate; do not combine migration with initial Macro changes by default.
- The initial GimliDS build and functional hardware baseline is established. PRG execution, D64 gameplay and D64 write-back remain open; perform them with known-good media and disposable writable disk copies when needed.
- Existing native configuration migration, normal dual-screen operation on intact hardware, upper-backlight electrical behavior, sleep/wake, quantitative performance and power measurements, and full save-state/media compatibility have not been established by these tests.
- Preserve the original native save/config formats and source baseline. No libmacro implementation, new hotkeys, toolchain migration, or modified emulator build was tested.
- This document covers GimliDS only. M0 baseline builds and hardware checks for the other reference emulators remain open. See [reference baseline](../analysis/baseline.md) and [common architecture](../analysis/common-architecture.md).
