# M4a — Global Settings

M4a is complete. The project owner reported that all M4a hardware tests passed on GimliDS, StellaDS and GameYob and requested milestone closure. The candidates remain local; the existing GameYob redistribution restrictions still apply.

## Approved scope

- **Quick Menu → Global Settings** edits the device-wide Macro Mode override (`Inherit`, `On`, `Off`) and Confirm Quit (`Off`, `On`). Use D-pad Up/Down to select a row, A to cycle its value or choose **Save Changes**, and B to discard the draft. The editor shows saved values when reopened, but the running emulator keeps its existing display and quit policy until process relaunch. Resume, Reset and ROM reload are not relaunches. Routine configuration requires no file editing.
- libmacro owns the editor and `/_nds/libmacro/settings.ini` on the volume selected by the native emulator at startup. The pinned devkitARM build uses the same default devoptab as the unqualified startup reader, then uses its explicit volume name even if the media directory changes. There are no emulator-specific overrides and no writes to TWiLight or native emulator settings. Macro Mode precedence and the default-off quit confirmation are unchanged. Themes and other UX changes remain outside M4a.
- Existing version-one files remain readable. Changing settings preserves unrelated sections, keys and standalone comments. Edited keys are rewritten; comments attached to those lines are not retained. Unsupported schemas, binary data and lines too long for safe editing are not rewritten. A failed save is reported and leaves the draft available for retry or cancellation.
- A save writes and closes `settings.tmp` before replacing the primary INI. For replacement the old INI is moved to `settings.bak`; an install failure attempts to restore it. If the primary is absent, startup and the editor can read the backup. This is not power-failure-atomic on FAT and does not guarantee recovery from torn FAT metadata. Do not remove the card or power off during a save.
- The three adapters use their existing pause, overlay and input gates. StellaDS keeps the synchronous, nonrecursive overlay's OAM and palette backup in main RAM. Only foreground configuration saves switch to a separate, 8-byte-aligned 4 KiB main-RAM stack. The switch preserves the original stack and does not mask IRQs; the pinned libnds IRQ dispatcher calls handlers in System mode on whichever foreground stack is active. The save-stack check reserves space for those handlers in addition to the reviewed FAT paths. Native snapshots still run on the original DTCM stack after the overlay unwinds. This does not change ARM7, native memory-map policy, rendering assignments or timing paths.

## Local hardware candidates

The binaries and `SHA256SUMS` are in `../m4a-hardware/` relative to the project root. Verify them with `cd ../m4a-hardware && sha256sum -c SHA256SUMS`. The source branches are `m4a/global-settings` in the project and in the isolated emulator checkouts under `../.m4a-candidate.mvpYpH/`. No branches or artifacts were pushed. The original emulator worktrees were not modified.

| Artifact | Emulator commit | Size (bytes) | SHA-256 |
| --- | --- | ---: | --- |
| `GimliDS-M4a-global-settings.nds` | `ca4eedf977de4065ab9ce4475a740d5d0f53aed3` | 891,392 | `a142aebdddbfaffc970abb8706a1169a3ecb2d5b0bcccf5badba78a14f84dc86` |
| `StellaDS-M4a-global-settings.nds` | `30a1e9d47ed7bb934c1b1408249d8059dd257823` | 1,284,096 | `701d691734696c8a222c7d069592bde31e3a5f9b17d2927b274b78bccb173d5c` |
| `GameYob-M4a-global-settings.nds` | `f2e4f77e809784652d8ed7652dcde51a37466c08` | 427,008 | `a40dbf2048b9e2dcf23fff354953bc233ae0e5e510ecff16eb2b9c1b5ed3f961` |

All three used libmacro and tests from project commit `6ccabccf90dd2936b0366520418d7e825c14f3bf` (libmacro tree `2aacfcfff18125a095d9037d8c92881a973e4d34`). Builds were made from clean checkouts with a read-only libmacro mount in `devkitpro/devkitarm@sha256:a998edf6b06416b5c053edbcd879abfa22b1b88e9cd3f267f5c4ee9fec71a93a` (devkitARM r65-1 with GCC 14.2.0, libnds 1.8.3-1, libfat-nds 1.1.5-1, ndstool 2.3.1-1). GimliDS and StellaDS used `SOURCE_DATE_EPOCH=1798112750` and `make clean && make -j1 LIBMACRO_DIR=/libmacro`. GameYob used the [pinned GameYob command](gameyob-m3d2c.md#local-candidate-and-reproducible-build) with `SOURCE_DATE_EPOCH=1504544685` after `make clean`. GimliDS emitted the serial LTO notice, StellaDS emitted no warnings, and GameYob emitted its nine inherited compiler warnings. All ARM7 payloads match the previously accepted candidates, including GameYob's ARM7i.

### Automated verification

The clean-checkout host runs passed under GCC 14.2.0:

```sh
python3 tests/libmacro-settings/run.py
python3 tests/gimlids-m2b/run.py ../GimliDS --libmacro libmacro
python3 tests/stellads-m3d1a/run.py ../StellaDS --libmacro libmacro
python3 tests/gameyob-m3d2b/run.py ../GameYob --libmacro libmacro
```

The settings tests cover first creation, replacement, mount pinning, launcher inheritance, unknown-key preservation, unsupported files, staging and install failure, backup recovery, menu cancellation and explicit saving. The existing suites cover native integration and snapshot/quit regressions.

The [linked StellaDS ARM9 check](integration-workflow.md#stellads-arm9-stack-budget) passed. The native snapshot creation path still has a minimum reviewed margin of **56 bytes**. Settings reads have at least **744 bytes** on the DTCM stack. The deepest reviewed settings save path used **2,648 bytes** of the 4,096-byte main-RAM stack, leaving **424 bytes** after reserving 1,024 bytes for SDK IRQ callbacks. These are static linked measurements of reviewed internal-SD paths, not runtime high-water marks or bounds for flashcart DLDI drivers. Logs, the linked StellaDS disassembly and symbol listing are under `../.m4a-candidate.mvpYpH/verified/`.

## Hardware acceptance checklist

Use disposable media and known-good content, with the three candidate hashes recorded together. For GameYob, hold L first, then R, then press SELECT to avoid its native R binding. For a first-save test on a converted device, begin with TWiLight Macro Mode On and a backup of any existing shared settings. Do not save an effective Macro Mode Off on a converted device: some native views may use the missing LCD. Check both directions on an intact device instead. If TWiLight itself updates its settings file as part of launcher use, distinguish that from any writes by the candidate.

The owner reported a pass for all agreed M4a tests on all three emulators in aggregate. The rows below record the checklist scope, not independently reported per-variant results. The device, screen modes and optional storage and launcher variants were not identified separately.

| Test | Checklist scope |
| --- | --- |
| `HWR-CAP-14` | Edit/cancel and gameplay restoration in each emulator; native GimliDS keyboard/main menu, StellaDS panel route, GameYob scaled and unscaled variants. |
| `HWR-CAP-15` | Internal SD: one fresh directory creation and a replacement in each candidate. Verify that each emulator observes the other candidates' saved preferences, and the writer does not change policy mid-session. For StellaDS, also exercise first creation and repeat a native snapshot after the settings save (`HWR-STL-07`). |
| `HWR-CAP-16` | Block staging on disposable media, retry after removing the blocker, and check future-version preservation. |
| `HWR-CAP-01`, `HWR-CAP-07`, `HWR-CAP-08`, `HWR-CAP-10`, `HWR-CAP-12`, `HWR-CAP-13`, `HWR-GEN-04` | Focused Macro routing, Quick Menu navigation and availability, confirm/cancel/quit via the Quick Menu and the held chord, launcher return and relaunch. |
| `HWR-CAP-02`, `HWR-CAP-03`, `HWR-CAP-04` | Intact dual-screen routing, Macro On/Off and Inherit precedence (including missing-file fallback), standalone and distinct SD/flashcard preference selection. Unspecified optional variants are not claimed individually. |

See the [hardware regression catalog](../testing/hardware-regression.md#capability-dependent-tests) for the procedures. The aggregate hardware acceptance does not establish performance measurements, flashcart driver stack bounds, or power-loss durability.
