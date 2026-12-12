# Roadmap

This roadmap is incremental and exploratory. Milestones describe intended outcomes, not delivery dates. Decisions may change when source analysis or hardware measurements provide new evidence.

## M0 — Emulator inventory and baseline builds

- [ ] Prepare an inventory of candidate DS/DSi emulators, including hands-on usability observations.
- [ ] Complete the initial reference selection: GimliDS, StellaDS and at least one emulator by a different author. ColecoDS is not part of the initial reference set.
- [ ] Identify upstream repositories, exact revisions, licenses and build requirements.
- [ ] Select and document a reproducible build environment; evaluate a containerized devkitARM setup against upstream requirements.
- [ ] Build the reference emulators without modifications and establish hardware baselines.

## M1 — Comparative source and architecture analysis

- [ ] Compare input handling, hotkeys, display routing, touch input, menu flow, configuration, file loading and launcher integration.
- [ ] Identify graphics/audio ownership, timing-sensitive code and frontend integration boundaries.
- [ ] Review licensing and upstream maintenance considerations.
- [ ] Establish a common UX specification and identify candidate reusable code.
- [ ] Investigate the TWiLight Menu++ Macro Mode setting, its location and semantics for relevant versions and storage devices.
- [ ] Document findings before selecting a library API or upstream integration strategy.

## M2 — Native Macro Mode in GimliDS

- [ ] Provide usable single-screen gameplay, keyboard and menus on the lower display.
- [ ] Define conflict-aware display/menu hotkeys and prevent unintended touch input.
- [ ] Respect the TWiLight Menu++ Macro Mode setting as a default when available.
- [ ] Preserve standalone and dual-screen behavior; investigate safe upper-backlight control.
- [ ] Verify on real hardware against the unmodified baseline.

## M3 — Shared native frontend library (libmacro)

- [ ] Extract proven display-routing and input-handling functionality from the reference work.
- [ ] Define a minimal interface between the library and each emulator.
- [ ] Integrate with StellaDS and exercise the interface with the independently authored reference emulator early.
- [ ] Keep time-critical rendering and audio paths native to each emulator unless measurements justify a change.

## M4 — Consistent in-game experience

- [ ] Standardize menu navigation, hotkeys and common actions.
- [ ] Introduce shared configuration and menu components as justified by the reference implementations.
- [ ] Account for different system requirements, including virtual keyboards and optional emulator capabilities.
- [ ] Test usability and regressions in Macro and dual-screen modes.

## M5 — Seamless TWiLight Menu++ integration

- [ ] Investigate and implement direct launch of supported content and safe return to the launcher.
- [ ] Reuse read-only TWiLight configuration where appropriate; do not require changes to TWiLight Menu++ itself.
- [ ] Verify configuration precedence and fallback behavior when launched standalone.
- [ ] Validate launch and return behavior on hardware, including applicable storage paths.

Proposed precedence: explicit emulator override, TWiLight Menu++ default, library fallback. An unset override must be distinguishable from explicitly enabling or disabling Macro Mode. Final semantics depend on source analysis and testing. Reading the Macro Mode default is already part of M1–M2, not deferred until M5.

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

- Third reference emulator and final candidate inventory.
- Toolchain and pinned build environment.
- Upstream integration strategy (forks, patches, submodules or another approach).
- Project licensing, library API and exact hotkey mappings.
- Configuration format, menu rendering and division of responsibilities.
- KC85 emulation components and accuracy/performance trade-offs.
