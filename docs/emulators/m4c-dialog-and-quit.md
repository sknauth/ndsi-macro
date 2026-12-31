# M4c — Dialog and Quit behavior refinement

M4c is complete. The owner reported that all hardware tests passed on M4c r2. The first candidates lacked the expected snapshot result notices; r2 retained immediate save/load and added or verified the dismissible results. The original candidates and report are retained in `../m4c-hardware/`. All binaries remain local. Existing [GameYob redistribution restrictions](gameyob.md#redistribution-prerequisites-for-this-revision) are unchanged.

## Behavior

- Informational and error dialogs show **A OR B: DISMISS**. Either fresh button closes the dialog with the same result. Confirmations still use A to confirm and B to cancel; pressing both does not confirm. Quick Menu Reset still always asks for confirmation. Shared menu navigation, dialog dimensions, themes and configuration are unchanged.
- Save State and Load State still dispatch immediately. GimliDS already showed outcome dialogs in source; the host checks now explicitly verify that its adapter presents them. GameYob and StellaDS show the result in a new overlay session after native I/O returns. StellaDS reports the native open, version, stream and close status; this does not add rollback, a new state format, or transactional storage.
- Removed the explanatory lines in Global Settings and the extra relaunch text from its saved notice. Macro inheritance and next-launch application still behave as before.
- Holding **L + R + D-Pad Down + B** for two seconds skips the quit confirmation. Native and Quick Menu Quit still honor `confirm_quit`. The shared quit policy distinguishes a serviced shortcut from a menu request; the IRQ still only samples and latches the hold. Existing hold timing, context gates, release filtering, pause/restore behavior and launcher handoff are retained.
- The bypass skips **only** the confirmation. It does not skip GimliDS's pending cartridge and drive checks, StellaDS's SaveKey busy guard or GameYob's native autosave/SRAM handling. The adapters keep their existing native cleanup and error handling. This does not add a new autosave status contract or change display/capture ownership.

## Local hardware candidates

The r2 binaries and `SHA256SUMS` are in `../m4c-r2-hardware/` relative to the project root. Verify them with `cd ../m4c-r2-hardware && sha256sum -c SHA256SUMS`.

| Artifact | Size (bytes) | SHA-256 |
| --- | ---: | --- |
| `GimliDS-M4c-r2-dialog-and-quit.nds` | 892,416 | `4da83e8577ed40129b8c8d989906995dd3b703279083412b437fddb339e772c5` |
| `StellaDS-M4c-r2-dialog-and-quit.nds` | 1,285,632 | `8ae543107bea5f50e551a520a718734bbb4ebcd95a0f5976179e37762d31d4f8` |
| `GameYob-M4c-r2-dialog-and-quit.nds` | 428,544 | `35be1307eedd6eac49ee01096f9f6b1239f0b81d4b192189c563518a02a95676` |

The accepted binaries were built from clean base checkouts plus the patches below. At closure the exact tested source deltas were committed on `m4c/dialog-and-quit` in this repository and in the isolated emulator checkouts under `../.m4c-r2-candidate.UYvEf9/verified/`. The isolated emulator source branches and binaries remain local. The original patches and `SHA256SUMS` are in `../.m4c-r2-candidate.UYvEf9/sources/`. For byte-for-byte reproduction use the recorded base plus patch with the [pinned M4a image and build commands](m4a-global-settings.md#local-hardware-candidates): GameYob derives its banner from the checked-out Git revision.

| Repository | Build base commit | Patch SHA-256 | Source commit |
| --- | --- | --- | --- |
| ndsi-macro (libmacro and tests) | `934fceceac96e4c22797e7dbdfbfd1029fb75dd9` | `b4f97520b6bf82737b791fb5ebdca54a60be214af805355a22298190e74e70b5` | `9c53bbf2d9b4f88c194885f6c950de35e68a4ea4` |
| GimliDS | `433d3b157467c53ea11466bd2ad4bdf428d91e56` | `fad7cdc434d37e250865da847be65d86e73d4015835cd8ccac0838080d9786f7` | `fd79654dce9fc61cadb90b422c19e2e707d00041` |
| StellaDS | `a8d7f4ba7232fefeb6ec2dfe398a0c5ad4c4f671` | `5ddce015523da8bbfc4f9e0cb73f6575dc32dd0bc3618d5560ff0cb40aa7a0af` | `80869e9f54b93a4c5bf6194550241b4826773634` |
| GameYob | `9809f69944c70f4b153adc586f10de1895a44416` | `cfc8a51560df7a52cf32b37ccddb770c15dac288c349a282e0ba59c0087368bd` | `11f39a78b88c8970b573d7d231d47145c22c614d` |

The [settings and emulator host suites](m4a-global-settings.md#automated-verification) passed, including menu confirmation, informational dismissal/release, successful held Quit with confirmation enabled, blocked quit and native-reset cases. The new blocked-shortcut cases exercise a busy C64 drive, busy SaveKey and a failed GameYob SRAM write. The tests also exercise both dismissal buttons after successful snapshots, failure presentation, and the absence of the removed Settings text. Both builds of each r2 candidate matched byte for byte. ARM7 and GameYob ARM7i match M4c r1. Logs and linked StellaDS results are in `../.m4c-r2-candidate.UYvEf9/verified/`. StellaDS retains the **56-byte** minimum reviewed native snapshot margin and **408 bytes** on the settings-save stack after the IRQ reserve; its snapshot acknowledgement presentation path has **2,296 bytes** of headroom. These static checks are not device measurements.

## Hardware acceptance

The owner reported in aggregate that all hardware tests passed on the M4c r2 candidates for GimliDS, StellaDS and GameYob. The table retains the planned checklist; individual results, device and screen-mode variants, and availability of optional failure fixtures were not reported separately. The pre-existing [GameYob display issues](gameyob-native-display-investigation.md) remain deferred.

| Test | Checklist scope |
| --- | --- |
| `HWR-CAP-19`, `HWR-GIM-17`, `HWR-STL-05`, `HWR-GYB-10` | All three: Reset cancel/confirm; dismiss the Global Settings saved notice and a detectable error with A and B on separate runs. Check held-button gating, the return page, and the original view/audio state. |
| `HWR-CAP-21` | All three: perform an immediate save and load, inspect both result notices, dismiss one with A and the other with B, and verify state readback. Try a detectable error only with a disposable fixture. Check that the Settings explanation is gone and the save notice still appears. |
| `HWR-CAP-08`, `HWR-CAP-13`, `HWR-CAP-20` | All three: with Confirm Quit On, check native and Quick Menu confirmation and the silent shortcut bypass. Try a short or interrupted hold, then a complete hold. Repeat supported native contexts, with StellaDS startup and gameplay, and GameYob scaled gameplay and native menu/chooser. Check Confirm Quit Off and launcher return. |
| `HWR-GIM-08`, `HWR-CAP-09`, `HWR-STL-04`, `HWR-GYB-07` | On disposable media, exercise any available blocked-quit fixture with Confirm Quit On. A held request must show the error and keep the emulator running. Clear the blockage, retry, and check saved-media or SRAM readback where applicable. Unavailable fixtures are not claimed. |

Use the [hardware regression catalog](../testing/hardware-regression.md#capability-dependent-tests). The aggregate acceptance does not establish separate intact dual-screen coverage.
