# M4a2 — Quick Menu navigation refinement

Hardware acceptance is pending. This change is implemented in libmacro only; the three emulator source revisions are the same as the [accepted M4a candidates](m4a-global-settings.md#local-hardware-candidates).

The primary Quick Menu keeps **Resume**, **Save State**, **Load State**, **Reset** and **Quit**. The footer shows **X:OPTIONS**. The **OPTIONS** page holds **Global Settings** and **Emulator Menu**. B returns to the primary page with the original row still focused; a fresh B there resumes. Canceling or saving Global Settings returns to Options. Emulator Menu still hands off to the existing native menu. Page changes use the same release gate as the primary menu and do not release native pause or display ownership. Capability and availability filtering, settings storage and next-launch application are unchanged.

## Local hardware candidates

The binaries and `SHA256SUMS` are in `../m4a2-hardware/` relative to the project root. Verify them with `cd ../m4a2-hardware && sha256sum -c SHA256SUMS`. Nothing was pushed or published.

| Artifact | Emulator commit | Size (bytes) | SHA-256 |
| --- | --- | ---: | --- |
| `GimliDS-M4a2-quick-menu.nds` | `ca4eedf977de4065ab9ce4475a740d5d0f53aed3` | 891,392 | `9d8dbe2795c3feb6ebe5666ece545ebf3e90f02e5a6b41e5ea612a0adf52b996` |
| `StellaDS-M4a2-quick-menu.nds` | `30a1e9d47ed7bb934c1b1408249d8059dd257823` | 1,284,608 | `e86d9d09eac3012bf009f5c3675a5e2f7206fd3e9e9ec88432578e058e513956` |
| `GameYob-M4a2-quick-menu.nds` | `f2e4f77e809784652d8ed7652dcde51a37466c08` | 427,520 | `d680e54509cda3226347836be5fa6abcb0ec260d9123b5168b93a1730cec613f` |

All three used libmacro and tests from project commit `ca453dd39306d866082b5542d906adde30efe051` on `m4a2/quick-menu-navigation` (libmacro tree `e12612669732de304b93cfb49bfd8e38cf294692`). The clean-checkout builds reused the [M4a pinned image, toolchain and commands](m4a-global-settings.md#local-hardware-candidates) and matched the pre-commit builds byte for byte. All ARM7 payloads, including GameYob ARM7i, match M4a. Build logs, host results and StellaDS linked measurements are under `../.m4a2-candidate.zfYcrW/verified/`.

The settings suite, shared menu tests and all three emulator host regression suites passed. New coverage includes held X/B during page switches, primary focus restoration, an empty Options page, capability filtering and native menu handoff. StellaDS’s linked ARM9 check passed: minimum headroom remains **56 bytes** on the native snapshot path and **424 bytes** on the settings-save stack after the IRQ reserve. The Settings read/open path has **696 bytes** of headroom. These are static checks of reviewed internal-SD paths.

## Hardware acceptance

Use the local candidates on disposable media. For GameYob, hold L first, then R, then press SELECT to open Quick Menu without invoking native R. Compare with the accepted M4a candidates on matching settings and content.

| Test | Selected variants | Result |
| --- | --- | --- |
| `HWR-CAP-17` | On all three emulators: primary and Options labels, held X and B, focus restoration, Global Settings cancel, and native menu handoff. Include GimliDS's native keyboard/menu, StellaDS's panel route and GameYob's scaled gameplay. | Not run |
| `HWR-CAP-10`, `HWR-CAP-12`, `HWR-CAP-13` | Check Resume, a dimmed Load State, a native snapshot round trip, Reset confirm/cancel, and Quit confirm/cancel. Verify guest input and audio on return. | Not run |
| `HWR-CAP-14`, `HWR-CAP-15` | Save a Confirm Quit change from Options on disposable media. Verify unchanged running policy, cross-emulator readback after relaunch, and no change to Macro routing or TWiLight settings. Restore the original preference in the UI. | Not run |

See the [hardware regression catalog](../testing/hardware-regression.md#capability-dependent-tests). Test the applicable intact dual-screen variants when hardware is available; do not infer them from a Macro run.
