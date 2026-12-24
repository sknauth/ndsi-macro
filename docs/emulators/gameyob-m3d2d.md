# M3d.2d — GameYob Reset and Emulator Menu

The project owner accepted the local M3d.2d candidate after all agreed Nintendo DSi XL Macro hardware tests passed. It extends [M3d.2c](gameyob-m3d2c.md) with Reset and Emulator Menu. The project owner granted final joint approval and closed M3d.2d for the accepted Nintendo DSi XL Macro scope.

## Native action integration

- **Reset.** Quick Menu uses the existing libmacro dialog with A to confirm and B to cancel. Cancel returns to Quick Menu with Reset selected. Confirmation releases the overlay and queues `resetGameboy()`, the same deferred ARM9 foreground request used by the native mapped Reset control. The existing core reset path performs initialization with the current ROM and native settings. Reset confirmation applies independently of `confirm_quit`.
- **Emulator Menu.** The adapter restores native sprite and display ownership before handing off to `displayMenu()` and `updateMenu()`. It uses native Menu/Pause behavior in both screen modes so gameplay stays paused while the native menu owns the controls. The native menu retains its categories, submenus, actions, option values and close paths. The shared Quit shortcut resumes when the native menu is ready, and shared Quick Menu entry stays gated while the native menu is active.
- **Return to gameplay.** Native menu actions own their requested display route, including setting changes made during the handoff. The adapter waits for the native display queue on entry and exit, manages the temporary mute and gates held controls across entry, lid wake and gameplay return. The original scaling route is restored for ordinary Quick Menu actions, while a native menu return uses the current native settings.
- **Shared menu and scope.** The menu offers Resume, Save State, Load State, Reset, Emulator Menu and Quit. Load uses the existing selected-slot availability check. The GameYob source change is confined to the ARM9 frontend adapter. The accepted emulation core, ARM7 firmware, libmacro tree and Quick Menu chord arbitration are reused.

## Reproducible local build

| Item | Exact value |
| --- | --- |
| Accepted GameYob base | `a1fa204a267b40d642128864cdbdc0fcb6643db6` |
| Candidate source | `38d7b86b7d9c81f76814628f1ccbd9ac580d82e0` on local `m3d2d/reset-and-native-menu` |
| libmacro | `45105382adf042b40b200536a418dc05fccab599`, tree `091b31965bc3e7372a55619f314ab58927196ad4` |
| Artifact | `/home/skna/devel/ndsi-workspace/GameYob-M3d2d-full-quick-menu.nds`, 421,888 B |
| SHA-256 | `b4073616b6a352aa4d1e0f7bdb502309d7db41ab444e7748939c535892166e26` |
| Build image | `devkitpro/devkitarm@sha256:a998edf6b06416b5c053edbcd879abfa22b1b88e9cd3f267f5c4ee9fec71a93a` |
| SDK | devkitARM r65-1 with GCC 14.2.0, libnds 1.8.3-1, libfat-nds 1.1.5-1, devkitARM CRT 1.2.6-1 and rules 1.5.1-1, grit 0.9.2-1, ndstool 2.3.1-1 |
| Local build records | `/tmp/gameyob-m3d2d.sGnPa3/{release,repeat}.log` and corresponding ELFs, maps, sections, symbols and disassembly under `release` and `repeat` |

Use the [pinned GameYob build command](gameyob-m3d2c.md#local-candidate-and-reproducible-build) with clean detached, tag-free checkouts of the candidate revision above. The command builds `gameyob_dsi.nds` with `SOURCE_DATE_EPOCH=1504544685` and the read-only pinned libmacro mount. Two independent builds produced byte-identical images and each emitted the nine [inherited compiler warnings](gameyob.md#compiler-warning-assessment) and zero linker warnings.

The candidate and GameYob implementation remain local under the existing [EZ-Flash and NiFi redistribution restrictions](gameyob.md#redistribution-prerequisites-for-this-revision). The pinned libmacro source retains its MIT notice.

## Resource comparison

All quantities are bytes. Both candidates were built with the same r65 toolchain.

| Metric | M3d.2c | M3d.2d | Delta |
| --- | ---: | ---: | ---: |
| NDS file | 421,376 | 421,888 | +512 |
| ARM9 main payload | 336,084 | 336,828 | +744 |
| ARM7 main payload | 58,616 | 58,616 | 0 |
| ARM9i / ARM7i payload | 348 / 4,056 | 348 / 4,056 | 0 / 0 |
| ARM9 static main RAM extent | 675,652 | 676,396 | +744 |
| ARM9 main `.bss` | 362,280 | 362,280 | 0 |
| ARM9 linked gap to heap end | 2,994,364 | 2,993,620 | −744 |
| ARM9 ITCM used / capacity | 22,200 / 32,512 | 22,200 / 32,512 | 0 |
| ARM9 DTCM data including `.sbss` | 596 | 596 | 0 |
| ARM7 static IWRAM extent | 63,716 | 63,716 | 0 |
| ARM9 / ARM7 linked foreground stack gap | 15,020 / 33,820 | 15,020 / 33,820 | 0 / 0 |

ARM7 and ARM7i are byte-identical to M3d.2c. ARM9i contents differ at the same size. The display paths reuse the existing VRAM, capture, DMA and FIFO assignments. Linked ARM9 foreground frames from gameplay through `RunSession` total 232 B. Native `updateMenu()` pushes another 16 B for its ordinary navigation path, leaving 14,772 B at entry to deeper callees. The 1,144 B Quick Menu selection frame has unwound by then. These figures exclude deeper native action and filesystem calls, IRQ nesting and runtime stack high-water.

## Automated verification

- `python3 tests/gameyob-m3d2b/run.py ../GameYob-M3d2b --libmacro libmacro` passed 36 adapter cases and the native snapshot I/O case under host GCC 14.2. The ten new adapter cases cover confirmed and canceled Reset, native menu entry and return, scale changes in both directions, pre-existing mute, Sound Off/On, lid and input gating, and the shared Quit shortcut inside the handed-off menu. The host harness exercises the production adapter and shared UI with hardware boundaries and native menu operations stubbed.
- The GameYob runner also passed on the M3d.2b base (11 cases), M3d.2c Quit commit (18 cases) and accepted combined M3d.2c revision (26 adapter cases and the native snapshot I/O case).
- `python3 tests/gimlids-m2a/run.py ../GimliDS --libmacro libmacro` and `python3 tests/gimlids-m2b/run.py ../GimliDS --libmacro libmacro` passed on `88c4712ff29d072ac27c2176adad56119461dea4`. `python3 tests/stellads-m3d1a/run.py ../StellaDS --libmacro libmacro` passed 26 adapter cases and the native snapshot-path case on `02f0e26abeec7683dc7db68b50e265187910027a`.

## Hardware acceptance

The project owner reported that all agreed hardware tests passed on Nintendo DSi XL Macro with `GameYob-M3d2d-full-quick-menu.nds`. The result is recorded in aggregate. The rows below identify the scope of the agreed checklist and the deferred intact-device variants.

| Tests | Focus | Recorded outcome |
| --- | --- | --- |
| [HWR-GYB-10](../testing/hardware-regression.md#gameyob) | Reset cancel and confirm, comparison with native Reset, GB/GBC display and audio, SRAM readback | Covered by aggregate Macro pass |
| HWR-GYB-11 | Native menu navigation and submenus, changes to scaling and sound, Advance Frame, native snapshots, ROM Exit and shared Quit | Covered by aggregate Macro pass |
| HWR-GYB-01 through HWR-GYB-09 and HWR-GEN-02 through HWR-GEN-04 | Chooser and direct launch, native menu and Suspend, staged chord, Resume, capture and lid, Unified Quit, native-slot snapshots and detectable errors | Covered by aggregate Macro pass |
| HWR-CAP-02 and intact variants of HWR-GYB-02, 04, 06, 07, 08, 10 and 11 | Intact dual-screen routes and both backlights, including return after setting changes | Deferred |

## Final architecture and code review

The review compared GameYob `38d7b86` with the accepted M3d.2c revision `a1fa204`. The only source diff is the ARM9 frontend adapter. The local artifact matched the recorded SHA-256 and both pinned build outputs byte for byte. The libmacro tree and both ARM7 payloads matched M3d.2c. All four GameYob host runs were repeated, with 11 cases for M3d.2b, 18 for Quit only, 26 plus native snapshot I/O for M3d.2c, and 36 plus native snapshot I/O for M3d.2d. The GimliDS/libmacro and StellaDS suites also passed again.

| Area | Finding |
| --- | --- |
| Shared policy and native action boundary | Libmacro still owns the menu, availability and dialog. Reset cancellation retains the selected row. Confirmation unwinds the overlay and schedules the same deferred reset as a mapped native Reset. The native foreground consumes the request, preserving the existing initialization and persistence behavior. |
| Native menu and display ownership | The handoff unwinds the overlay and uses native Menu/Pause, `displayMenu()` and `updateMenu()`. Native options own the resulting route, so the adapter does not reapply the initial scaling choice on exit. The linked navigation path has 14,772 B before deeper callees. That figure is a static frame count and excludes deeper native calls and IRQ nesting. |
| Audio and input | The adapter keeps its temporary mute through the native menu and respects the resulting native Sound setting. Entry and exit block carried input, and native navigation waits for release after lid wake. Quick Menu reentry stays gated during the native menu. The shared Quit sampler resumes after handoff and still routes Quit through the existing foreground path. |
| Exceptional paths | The existing display lease or capture handoff can decline entry. The display queue wait is bounded. If it expires on native menu entry or exit, the queued callbacks remain responsible for finishing the route, with no separate timeout message. The accepted Macro run establishes ordinary operation on the reported device. The native FIFO remains asynchronous, and runtime stack high-water remains unmeasured. |

The review found no blocker for the agreed Macro scope. Intact dual-screen and upper-backlight validation remain deferred. The [native snapshot and SRAM limits](gameyob-m3d2c.md#native-action-review-and-implementation) and [EZ-Flash and NiFi redistribution prerequisites](gameyob.md#redistribution-prerequisites-for-this-revision) retain their scope. The candidate stays local.

The [final joint approval](m3d-joint-review.md#joint-approval-and-closure) closes M3d.2d and overall M3d for the accepted Nintendo DSi XL Macro scope.
