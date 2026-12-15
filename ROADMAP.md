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

### M2b — Quit lifecycle (pending)

- [ ] Integrate device-wide configurable normal quit confirmation with native pause and resume. Preserve pending writes, cleanup and error handling on both confirmation paths. Full direct-content launcher integration remains M5.

## M3 — Shared native frontend library (libmacro)

- [ ] Extract proven display, input, configuration and lifecycle functionality from the native GimliDS integration; avoid a speculative API.
- [ ] Define a minimal interface between the library and each emulator.
- [ ] Integrate with StellaDS and exercise the interface with an independently authored reference emulator early (GameYob is proposed). Validate portability to BlocksDS before claiming SDK independence.
- [ ] Keep time-critical rendering and audio paths native to each emulator unless measurements justify a change.

## M4 — Consistent in-game experience

- [ ] Standardize menu navigation, hotkeys and common actions.
- [ ] Extend shared configuration and introduce a small common Quick Menu alongside native advanced menus as justified by the reference implementations. Keep Macro Mode and quit confirmation centrally configured.
- [ ] Expose native save/load capabilities without introducing a common serialization format; validate operation results and safe transitions.
- [ ] Account for different system requirements, including virtual keyboards and optional emulator capabilities.
- [ ] Test usability and regressions in Macro and dual-screen modes.

## M5 — Seamless TWiLight Menu++ integration

- [ ] Investigate and implement direct launch of supported content and safe return to the launcher.
- [ ] Reuse read-only TWiLight configuration where appropriate; do not require changes to TWiLight Menu++ itself.
- [ ] Verify configuration precedence and fallback behavior when launched standalone.
- [ ] Validate launch and return behavior on hardware, including applicable storage paths.

Agreed configuration policy: explicit global libmacro Macro preference, then the read-only TWiLight Menu++ preference, then a built-in fallback. An unset override is distinct from explicit on/off. Quit confirmation is also global, independent of Macro Mode and TWiLight settings; disabling it must not bypass safe shutdown. Neither preference has per-emulator overrides or requires a configuration UI. File format, path, parser and default values remain provisional. Reading the Macro default and testing native exit are already part of M1–M2; full direct content launch remains M5. Use TWiLight extension-based launch configurations where supported, initially without launcher source patches.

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

- Future candidate selection beyond the six initial references.
- Toolchain and pinned build environment.
- How to pin and consume the future shared library across emulator builds.
- Project licensing, library API and exact hotkey mappings.
- Configuration path, format, parser, schema and built-in defaults (global scope is agreed).
- Menu rendering, safe native lifecycle hooks, persistence error reporting and exact adapter boundaries.
- Direct C64 disk autostart policy and verified launcher return behavior.
- Quantitative hardware acceptance criteria, including timing and resource usage.
- KC85 emulation components and accuracy/performance trade-offs.
