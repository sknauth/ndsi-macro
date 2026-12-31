# Roadmap

This roadmap is incremental and exploratory. Milestones describe intended outcomes, not delivery dates. Decisions may change when source analysis or hardware measurements provide new evidence.

The initial static source analysis (AP01–AP12) is documented. The GimliDS baseline is established and M2a passed its DSi XL Macro regression tests. Broader hardware validation remains open. See the [baseline](docs/analysis/baseline.md) and [common architecture proposal](docs/analysis/common-architecture.md).

## M0 — Emulator inventory and baseline builds

- [x] Prepare an inventory of candidate DS/DSi emulators, including hands-on usability observations.
- [x] Complete the initial reference selection: GimliDS, StellaDS, GameYob, S8DS, NesDS and NitroGrafx. ColecoDS is not part of the initial reference set.
- [x] Identify upstream repositories, exact reference revisions, preliminary license evidence and build requirements (AP01–AP03). Full license and dependency review remains open.
- [x] Establish the pinned GimliDS build environment and record the image digest, packages, source revision, build command and artifact hash. See the [GimliDS baseline](docs/emulators/gimlids.md).
- [x] Build unmodified GimliDS and establish an initial functional DSi XL Macro hardware baseline.
- [ ] Establish pinned unmodified builds and hardware baselines for the remaining references before modifying each of them, including the BlocksDS/Wonderful family.

## M1 — Comparative source and architecture analysis

- [x] Compare input handling, hotkeys, display routing, touch input, menu flow, configuration, file loading and launcher integration.
- [x] Identify graphics/audio ownership, timing-sensitive code and frontend integration boundaries.
- [x] Document preliminary licensing findings (AP03); identify unresolved permissions.
- [ ] Complete the license and dependency review required before combining or distributing code; evaluate upstream maintenance considerations.
- [x] Identify candidate reusable concepts and code, including NDS_Shared, without importing code or assets.
- [ ] Establish a common UX specification, including conflict-aware default hotkeys and renderer decisions as evidence becomes available.
- [x] Identify TWiLight Menu++ v27.25.1 Macro Mode setting, source-level path and SD/flashcard selection semantics (AP09).
- [ ] Verify actual filesystem accessibility and setting resolution on hardware.
- [x] Document AP01–AP12 and consolidate the architecture proposal before selecting a library API or upstream integration strategy.

## M2 — Native Macro Mode in GimliDS

### M2a — Native Macro proof (complete)

- [x] Implement lower-screen gameplay, keyboard, native menus and file chooser. Add a provisional display hotkey and filter input across view changes.
- [x] Resolve the device-wide Macro preference at startup from the optional global override, read-only TWiLight settings and built-in fallback.
- [x] Pass the nine revision 2 hardware regression tests on DSi XL Macro. The project owner also confirmed **EXIT MENU** and return to TWiLight Menu++ via **QUIT GIMLIDS** in the initial run. See the [M2a hardware report](docs/emulators/gimlids-m2.md).
- [x] Preserve and rerun the 17 configuration cases and five input sequences as [version-controlled host tests](docs/emulators/gimlids-m2.md#host-regression-tests). Document the [upstream integration workflow](docs/emulators/integration-workflow.md).

### Outstanding validation

- [ ] Verify normal dual-screen operation and native LCD Swap on intact hardware.
- [ ] Check upper-backlight behavior, lid sleep and wake, and launcher handoff in other supported environments.
- [ ] Verify standalone startup, SD and flashcard selection, and preference resolution and fallback on device.
- [ ] Complete the matched baseline comparison for pacing, responsiveness and SID audio, and record outstanding media and error-path checks.

### M2b — Quit lifecycle (complete)

- [x] Route native **QUIT GIMLIDS** and the two-second **L + R + Down + B** shortcut through one path in Macro and dual-screen modes. Support global `confirm_quit=on/off`, default off, with native pause restoration after cancel.
- [x] Check pending writes before native cleanup and SDK exit. Extend the host suite and build the [M2b hardware test build](docs/emulators/gimlids-m2b.md#hardware-test-build).
- [x] Record the owner's [hardware result](docs/emulators/gimlids-m2b.md#hardware-validation). Quit and cancel worked as intended, with 14 of 15 checks passed before the D64 follow-up.
- [x] Verify Fast Drive D64 persistence by remounting the disk after emulator restart and loading and running the saved program.
- [ ] Diagnose True Drive's `?FILE NOT FOUND` on directory load and repeat the D64 write and readback check. Keep busy-drive, error-path and the remaining [persistence and hardware validation](docs/emulators/gimlids-m2b.md#outstanding-validation) open. Full direct-content launcher integration remains M5.

## M3 — Shared native frontend library (libmacro)

### M3a — Extract existing functionality (complete)

- [x] Extract the configuration, display shortcut input filter and quit policy used by GimliDS into a small `libmacro` source library. Keep hardware access and native emulator operations in GimliDS.
- [x] Run the M2b regression suite, build the native test artifact, and publish the [matching source revisions and artifact checksum](docs/emulators/gimlids-m3a.md#native-build).
- [x] Verify functional equivalence to M2b on the DSi XL Macro. The project owner reported [17 of 17 hardware checks passed](docs/emulators/gimlids-m3a.md#hardware-acceptance).
- [x] Complete and accept the [architecture review](docs/emulators/gimlids-m3a.md#accepted-architecture-review).

### M3b — Shared Quick Menu and confirmation dialog (complete)

- [x] Implement the shared Quick Menu and dialog. Enable **Resume** and **Quit** in GimliDS and display other supported actions as unavailable until their M3c integration.
- [x] Draw confirmation over the current view with independent glyphs. Enable **L+R+SELECT** provisionally in GimliDS with explicit chord precedence and centralized shared hotkeys. See the [M3b candidate](docs/emulators/gimlids-m3b.md).
- [x] Record the project owner's [successful hardware acceptance on Nintendo DSi XL Macro](docs/emulators/gimlids-m3b.md#hardware-acceptance) and close M3b for that scope.
- [ ] Validate the Quick Menu and dialog on intact dual-screen hardware, including both native LCD Swap positions.
- [ ] Deliberately induce storage write failures and verify error presentation and return to the emulator. See the [outstanding M3b checks](docs/emulators/gimlids-m3b.md#remaining-hardware-validation).

### M3c — Connect native GimliDS operations (complete)

- [x] Connect **Save State**, **Load State**, **Reset** and **Emulator Menu** to native GimliDS operations. Retain native menus and the `.gss` format.
- [x] Run host regressions and the native build, and publish the [M3c test candidate](docs/emulators/gimlids-m3c.md#native-build-and-provenance).
- [x] Record [hardware acceptance on Nintendo DSi XL Macro](docs/emulators/gimlids-m3c.md#hardware-acceptance). `HWR-GIM-14`, `HWR-GIM-15`, `HWR-GIM-17`, `HWR-GIM-18` and the M3b regression checklist passed.
- [ ] Prepare fixtures and run `HWR-GIM-16`. Snapshot error handling remains unverified on hardware.
- [ ] Complete [intact dual-screen validation and the previously deferred hardware checks](docs/emulators/gimlids-m3c.md#remaining-hardware-validation).

### M3d — Integrate StellaDS, then GameYob

M3d is complete for the accepted Nintendo DSi XL Macro scope after [final joint approval](docs/emulators/m3d-joint-review.md). Outstanding validation, native limitations and redistribution restrictions retain their documented scope.

#### M3d.1 — StellaDS integration

Complete for Nintendo DSi XL Macro with the accepted `StellaDS-M3d1c2-native-actions.nds`. The outstanding validation and native persistence items below retain their scope.

- [x] Establish a reproducible build of unmodified StellaDS at the audited revision and publish the [hardware test candidate](docs/emulators/stellads.md#published-hardware-candidate).
- [x] Record [native baseline acceptance on Nintendo DSi XL Macro](docs/emulators/stellads.md#hardware-acceptance). The project owner reported all agreed Macro checks passed.
- [ ] Complete intact dual-screen validation and dedicated SaveKey persistence tests.
- [x] Compare the audited StellaDS source with the accepted GimliDS M3c adapter and [agree on the integration stages](docs/emulators/stellads-integration.md).
- [x] **M3d.1a — Macro Mode, overlay and Resume.** The [corrected candidate passed all focused Nintendo DSi XL Macro checks](docs/emulators/stellads-m3d1a.md#focused-hardware-regression). Direct ROM launch via TWiLight Menu++ also passed. The [architecture review](docs/emulators/stellads-m3d1a-review.md) is complete.
- [ ] Complete the [deferred M3d.1a variants](docs/emulators/stellads-m3d1a.md#remaining-validation), including detailed timing and halt preservation. Multi-action rendering passed in M3d.1b.
- [x] **M3d.1b — Unified Quit Lifecycle.** The project owner accepted [all agreed Nintendo DSi XL Macro hardware checks](docs/emulators/stellads-m3d1b.md#hardware-acceptance) and the [joint architecture and code review](docs/emulators/stellads-m3d1b.md#architecture-and-code-review).
- [ ] Track the [outstanding M3d.1b validation](docs/emulators/stellads-m3d1b.md#hardware-checklist) and [SaveKey deferrals](docs/emulators/stellads-m3d1b.md#savekey-boundary-and-deferrals), including write-status improvements, persistence tests, transactional storage and emulator-specific bug fixes.
- [x] **M3d.1c — Native Actions.** The project owner accepted the [corrected Nintendo DSi XL Macro candidate](docs/emulators/stellads-m3d1c.md#hardware-acceptance) and [joint architecture and code review](docs/emulators/stellads-m3d1c.md#architecture-and-code-review). The 56-byte snapshot creation stack margin is a known maintenance constraint. Future StellaDS project builds require the [linked ARM9 stack-budget check](docs/emulators/integration-workflow.md#stellads-arm9-stack-budget).
- [ ] Retain the [deferred M3d.1c hardware checks](docs/emulators/stellads-m3d1c.md#hardware-checklist) and [native persistence limitations](docs/emulators/stellads-m3d1c.md#native-limitations-and-deferrals), including induced storage errors, extended snapshot error handling, transactional writes and cross-build compatibility.

#### M3d.2 — GameYob integration

The project owner approved the four stages below. Preserve native menus, persistence and timing-sensitive paths. Validate BlocksDS separately before claiming SDK independence.

- [x] **M3d.2a — Native Baseline.** [Final joint review and hardware acceptance](docs/emulators/gameyob.md#final-m3d2a-joint-review) are complete for Nintendo DSi XL Macro on unmodified v0.5-hotfix `ed65554`. The [failed `45599fb` baseline and diagnostic findings](docs/emulators/gameyob-m3d2a-regressions.md) remain historical references. The warning assessments, outstanding intact dual-screen validation and binary redistribution prerequisites remain recorded.
- [x] **M3d.2b — Macro Mode, Quick Menu and Resume.** The owner accepted the [local candidate on Nintendo DSi XL Macro](docs/emulators/gameyob-m3d2b.md#hardware-acceptance-results) and approved the [final joint review](docs/emulators/gameyob-m3d2b.md#final-architecture-and-code-review). The accepted scope retains the scaling and overlay strategy. Intact dual-screen and upper-backlight checks and the redistribution prerequisites remain open.
- [x] **M3d.2c — Unified Quit, Save State and Load State.** All agreed [Nintendo DSi XL Macro hardware tests](docs/emulators/gameyob-m3d2c.md#hardware-acceptance) passed and the owner approved the [final joint review](docs/emulators/gameyob-m3d2c.md#final-architecture-and-code-review). Intact dual-screen and upper-backlight validation and the redistribution prerequisites remain open.
- [x] **M3d.2d — Reset and Emulator Menu.** All agreed [Nintendo DSi XL Macro hardware tests](docs/emulators/gameyob-m3d2d.md#hardware-acceptance) passed and the owner approved the [final joint review](docs/emulators/m3d-joint-review.md#joint-approval-and-closure).

## M4 — Consistent in-game experience

M4 remains queued.

- [ ] Standardize menu navigation, hotkeys and common actions.
- [ ] Evaluate order-independent arbitration for the GameYob Quick Menu hotkey while preserving native button functions, including standalone R. In the current staged chord, L must be held before pressing R, which makes the shortcut harder to use. This UX item does not block M3d.2c.
- [ ] Refine Quick Menu behavior and shared configuration after M3 integration. Keep Macro Mode and quit confirmation centrally configured.
- [ ] Evaluate the visual transition from Quick Menu to the smaller quit confirmation dialog. The design decision remains open.
- [ ] Discuss whether reset confirmation should be configurable.
- [ ] Evaluate consistent A/B semantics across confirmation and informational dialogs.
- [ ] Discuss letting the held two-second Quit shortcut bypass confirmation while native and Quick Menu Quit continue to respect global `confirm_quit`. Keep the shared readiness check and native cleanup for all entry points.
- [ ] Expose native save/load capabilities without introducing a common serialization format; validate operation results and safe transitions.
- [ ] Account for different system requirements, including virtual keyboards and optional emulator capabilities.
- [ ] Test usability and regressions in Macro and dual-screen modes.

### M4a - Global settings
- [x] [Shared Global Settings](docs/emulators/m4a-global-settings.md) passed all agreed hardware tests on GimliDS, StellaDS and GameYob. Device-wide Macro Mode and Confirm Quit changes apply on next launch.

### M4a2 - Quick Menu navigation refinement
- [x] The [two-page Quick Menu](docs/emulators/m4a2-quick-menu-navigation.md#hardware-acceptance) passed the owner’s hardware test. Resume, Save State, Load State, Reset and Quit stay on the primary page; X opens Options for Global Settings and Emulator Menu, and B returns.

### M4b - UI Color themes
- [x] [Shared color themes](docs/emulators/m4b-color-themes.md#hardware-acceptance) completed hardware acceptance. Global Settings offers DSi XL-inspired Wine Red, Dark Brown, Yellow, Green and Blue (default), plus High Contrast. Saved themes apply on next launch.

The [two pre-existing native GameYob display issues](docs/emulators/gameyob-native-display-investigation.md) were reproduced on unmodified `ed65554`. Their correction is deferred outside M4b.

## M5 — Seamless TWiLight Menu++ integration

- [ ] Investigate and implement direct launch of supported content and safe return to the launcher.
- [ ] Reuse read-only TWiLight configuration where appropriate; do not require changes to TWiLight Menu++ itself.
- [ ] Verify configuration precedence and fallback behavior when launched standalone.
- [ ] Validate launch and return behavior on hardware, including applicable storage paths.

An explicit global libmacro Macro preference takes precedence over the read-only TWiLight Menu++ preference and the built-in fallback. An unset override is distinct from explicit on/off. Quit confirmation is global and independent of Macro Mode and TWiLight settings. In M2b, `confirm_quit=on/off` defaults to off and both quit entry points use the same safe shutdown. Both preferences are edited in the global file. Reading the Macro default and testing native exit are part of M1–M2. Full direct content launch remains M5. Use TWiLight extension-based launch configurations where supported, initially without launcher source patches.

## M6 — Validation and expansion

- [ ] Verify portability across the initial reference emulators and evaluate additional candidates.
- [ ] Document integration, performance, limitations and regression tests.
- [ ] Revisit upstream contributions where useful. Submitting or landing changes upstream remains optional.

## M7 — KC85DS (independent emulator development)

Develop a native KC85/3 and KC85/4 emulator with `libmacro` as its frontend. The implementation is intended as a learning project; reuse of suitable existing emulation components is permitted subject to review and licensing.

- [ ] Study hardware documentation and available reference implementations.
- [ ] Evaluate reusable U880/Z80, PIO and CTC components, including floooh/chips.
- [ ] Prototype CPU, memory, graphics and timing; benchmark on DSi hardware.
- [ ] Add CAOS/BASIC boot, keyboard, sound and supported file loading.
- [ ] Integrate with libmacro and TWiLight Menu++.
- [ ] Evaluate expansion modules and additional peripherals separately.

The early performance prototype may run in parallel with M1–M3. Full-speed emulation, display readability and compatibility are goals to verify, not established results.

## Open decisions

- Discuss the scope of emulator-specific error-path testing and possible native persistence improvements, including transactional snapshot writes. Decide separately whether emulator-internal work belongs in the project scope.
- Future candidate selection beyond the six initial references.
- Toolchain and pinned build environment.
- How emulator builds will enforce the agreed binding to a specific libmacro revision.
- Licensing beyond libmacro, library API and exact hotkey mappings.
- Shared library configuration format, path, parser and schema evolution beyond the implemented M2 settings.
- Menu rendering, safe native lifecycle hooks, persistence error reporting and exact adapter boundaries.
- Direct C64 disk autostart policy and verified launcher return behavior.
- Quantitative hardware acceptance criteria, including timing and resource usage.
- KC85 emulation components and accuracy/performance trade-offs.
