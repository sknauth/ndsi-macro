# M4a2 — Quick Menu navigation refinement

Hardware acceptance is pending. This change is implemented in libmacro only; the three emulator source revisions are the same as the [accepted M4a candidates](m4a-global-settings.md#local-hardware-candidates).

The primary Quick Menu keeps **Resume**, **Save State**, **Load State**, **Reset** and **Quit**. The footer shows **X:OPTIONS**. The **OPTIONS** page holds **Global Settings** and **Emulator Menu**. B returns to the primary page with the original row still focused; a fresh B there resumes. Canceling or saving Global Settings returns to Options. Emulator Menu still hands off to the existing native menu. Page changes use the same release gate as the primary menu and do not release native pause or display ownership. Capability and availability filtering, settings storage and next-launch application are unchanged.

## Hardware acceptance

Use the local candidates on disposable media. For GameYob, hold L first, then R, then press SELECT to open Quick Menu without invoking native R. Compare with the accepted M4a candidates on matching settings and content.

| Test | Selected variants | Result |
| --- | --- | --- |
| `HWR-CAP-17` | On all three emulators: primary and Options labels, held X and B, focus restoration, Global Settings cancel, and native menu handoff. Include GimliDS's native keyboard/menu, StellaDS's panel route and GameYob's scaled gameplay. | Not run |
| `HWR-CAP-10`, `HWR-CAP-12`, `HWR-CAP-13` | Check Resume, a dimmed Load State, a native snapshot round trip, Reset confirm/cancel, and Quit confirm/cancel. Verify guest input and audio on return. | Not run |
| `HWR-CAP-14`, `HWR-CAP-15` | Save a Confirm Quit change from Options on disposable media. Verify unchanged running policy, cross-emulator readback after relaunch, and no change to Macro routing or TWiLight settings. Restore the original preference in the UI. | Not run |

See the [hardware regression catalog](../testing/hardware-regression.md#capability-dependent-tests). Test the applicable intact dual-screen variants when hardware is available; do not infer them from a Macro run.
