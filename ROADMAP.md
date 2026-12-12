# Roadmap

This roadmap is incremental and exploratory. Milestones describe intended outcomes, not delivery dates. Decisions may change when source analysis or hardware measurements provide new evidence.

The initial static source analysis (AP01–AP12) is documented; build, hardware and implementation gates remain open. See the [baseline](docs/analysis/baseline.md) and [common architecture proposal](docs/analysis/common-architecture.md).

## M0 — Emulator inventory and baseline builds (current technical focus)

- [x] Prepare an inventory of candidate DS/DSi emulators, including hands-on usability observations.
- [x] Complete the initial reference selection: GimliDS, StellaDS, GameYob, S8DS, NesDS and NitroGrafx. ColecoDS is not part of the initial reference set.
- [x] Identify upstream repositories, exact reference revisions, preliminary license evidence and build requirements (AP01–AP03). Full license and dependency review remains open.
- [ ] Select and document a reproducible containerized devkitARM environment for GimliDS; record SDK/compiler versions, image digest, source revision, build command and artifact hash.
- [ ] Build unmodified GimliDS and establish a real DSi XL hardware baseline.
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

- [ ] Provide usable single-screen gameplay, keyboard, native menus and file chooser on the lower display.
- [ ] Define conflict-aware display/menu hotkeys and prevent unintended touch input.
- [ ] Respect the read-only TWiLight Menu++ Macro Mode preference with an optional device-wide override; no emulator-specific setting or dedicated configuration UI.
- [ ] Integrate native pause/resume and device-wide configurable normal quit confirmation without bypassing pending writes or cleanup. Verify native exit/return where supported; full direct-content launcher integration remains M5.
- [ ] Preserve standalone and dual-screen behavior; investigate safe upper-backlight control.
- [ ] Verify on real hardware against the unmodified baseline.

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
- [ ] Evaluate upstream contributions and a sustainable maintenance strategy.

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
- Upstream integration strategy (forks, patches, submodules or another approach).
- Project licensing, library API and exact hotkey mappings.
- Configuration path, format, parser, schema and built-in defaults (global scope is agreed).
- Menu rendering, safe native lifecycle hooks, persistence error reporting and exact adapter boundaries.
- Direct C64 disk autostart policy and verified launcher return behavior.
- Quantitative hardware acceptance criteria, including timing and resource usage.
- KC85 emulation components and accuracy/performance trade-offs.
