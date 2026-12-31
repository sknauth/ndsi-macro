# Development guidelines for AI agents and contributors

## Purpose

This project is a learning environment for embedded development and AI-assisted software engineering. Favor understandable, verifiable changes over rapid feature generation. The project owner makes architectural decisions and performs hardware validation; AI agents assist with research, implementation, review and debugging.

Read `README.md` and `ROADMAP.md` before starting work. Consult `docs/analysis/baseline.md` and `docs/analysis/common-architecture.md` and the relevant topic analysis for implementation tasks. Preserve agreed project goals and scope. Treat proposed interfaces and defaults as provisional, not approved by the mere existence of a committed analysis document.

## Workflow

Follow the [development and validation workflow](docs/emulators/integration-workflow.md#development-and-validation-workflow) in this order:

1. Implement the agreed change.
2. Run automated regression tests and the native build.
3. Commit and push the test candidate to the agreed branches. Record the exact commit SHA in each participating repository and the artifact filename and SHA-256 together.
4. Validate that candidate on hardware. Select applicable cases from the [hardware regression suite](docs/testing/hardware-regression.md) according to the changes and their impact. Record results in the milestone report. Until device results are recorded, hardware validation is pending.
5. Review the architecture, implementation and verification together with the project owner. Make corrections in follow-up commits, preserve published history, and repeat the affected verification for the new candidate.
6. Close the milestone after joint review and acceptance. Record the outcome and any agreed deferrals in the milestone report and roadmap.

- Work incrementally on the current milestone. Do not start unrelated features or broad refactoring without agreement.
- Inspect the actual source and build requirements before proposing implementation details. Distinguish verified facts from assumptions.
- Explain non-obvious hardware behavior, trade-offs and changes so the project owner can understand them.
- Prefer small, focused, reviewable patches and descriptive commit messages in English.
- Preserve unrelated user changes. Do not commit, push, publish, fork or change remote repositories without authorization.
- Ask before introducing significant dependencies, selecting a license or making consequential architectural changes.
- Keep repository documentation and code comments in English. Development discussions may be in German.

## Architecture

- Aim for a shared native frontend library (`libmacro`), not a full replacement for existing emulation cores.
- Preserve upstream-specific optimizations and keep changes to time-critical CPU, graphics and audio paths minimal.
- Put new behavior in focused modules. Connect them through narrow emulator-specific integration points, and keep emulator-specific adapters in their forks.
- Design for more than one upstream author. Validate abstractions against independently developed emulators.
- Support Macro Mode and normal dual-screen operation. Keep standalone use possible.
- Treat Macro Mode as a device-wide preference. Resolve an explicit global libmacro override first, then the read-only TWiLight Menu++ Macro preference, then a built-in fallback. Never write TWiLight settings. Verify version-specific details and actual mount paths.
- Normal quit confirmation is a device-wide preference independent of Macro Mode. `confirm_quit=on/off` defaults to off. Both preferences apply to all integrated emulators and have no emulator-specific overrides. Edit them in the shared Quick Menu's Global Settings page; saves take effect on the next launch. Existing version-one settings files remain readable. Route normal quit requests from menus and shortcuts through the same safe shutdown, including pending writes, cleanup and error handling. The quit shortcut is L + R + D-Pad Down + B held for two seconds in either screen mode. It bypasses confirmation only; native and Quick Menu Quit still honor Confirm Quit.
- Do not impose a common save-state format on different emulators. Expose emulator-specific capabilities through appropriate interfaces.
- Avoid speculative APIs and unnecessary abstraction. Establish the native GimliDS Macro integration first, then extract demonstrated shared functionality. Keep emulator-specific adapters local to their emulator.
- Preserve native ARM7 firmware, main loop, timing, input sampling, graphics and audio resource ownership. Do not assign new VRAM, DMA, timers, IRQs or FIFO channels without a verified resource audit. Separate LCD routing, engine/layer power and backlight policy.
- Coordinate input suppression, display transitions, pause ownership and native audio state at safe execution boundaries. Preserve prior pause and mute states; avoid blocking UI or filesystem operations in IRQ or timing-critical paths.
- Preserve native menus, specialist controls and persistence formats. The shared Quick Menu serves Macro and dual-screen modes. Its initial actions are Resume, Save State, Load State, Reset, Emulator Menu and Quit, with availability based on emulator capabilities and current state. Treat L+R+SELECT as provisional until conflicts with existing bindings have been checked.
- For KC85DS, maintain a separation between the emulated system and the native frontend. Consider existing components rather than automatically reimplementing them.

## Embedded development and verification

- Prefer documented hardware and SDK interfaces; verify register use and timing assumptions.
- Consider ARM9/ARM7 responsibilities, memory limits, VRAM, DMA, alignment and resource ownership where relevant.
- Run the [linked ARM9 stack-budget check](docs/emulators/integration-workflow.md#stellads-arm9-stack-budget) for every future StellaDS project build. Record the result and minimum measured headroom before publishing a candidate.
- Establish reproducible, unmodified upstream builds before patching reference emulators. Start with GimliDS; record pinned source, SDK/compiler versions, image digest (when containerized), build command and artifact hash. Keep both devkitARM and BlocksDS families in scope without assuming binary or source portability.
- Measure performance on real hardware before claiming full speed or no regressions. Record hardware, build revision, settings and measurement method.
- Use host-side tests and emulator-based tests where useful, but do not treat them as substitutes for physical-device validation.
- Keep automated regression tests and their runners in version control. Exercise production code where practical and stub hardware or filesystem boundaries as needed. Record the command, source revision, environment and results.
- Keep hardware procedures in the shared catalog under stable IDs. Add or update cases when device behavior or capabilities change. Record the selected cases, variants, outcomes and deferred coverage in the milestone report. Preserve the scope of any result reported only as an aggregate.
- Make host tests and native builds runnable non-interactively from clean checkouts for future GitHub Actions use. Keep the host suite independent of the console SDK where practical, and pin native build tools and dependencies. See [integration and verification](docs/emulators/integration-workflow.md).
- Check hotkey conflicts, input state transitions, touch routing, menu visibility, startup and return-to-launcher behavior where applicable.
- Report exactly what was built, tested or not tested. Never fabricate results.

## Upstream and licensing

- Record source URLs, upstream revisions and license terms before importing code.
- Verify compatibility before combining or redistributing code. Preserve copyright and license notices.
- Keep each emulator fork's default branch (`main` or `master`) an upstream-only mirror. Synchronize it by fast-forwarding to the upstream default branch.
- Bring upstream updates into project work on dedicated integration branches. Preserve published history through merges. Keep validated commits and their build records available.
- Keep changes suitable for upstream review where feasible, and distinguish local integration from upstream fixes. Upstream submissions are optional and require the project owner's approval.
- Do not commit proprietary ROMs, firmware, BIOS dumps, credentials or other material without appropriate redistribution rights.

## Documentation

- Record significant architectural decisions, alternatives, constraints and rationale.
- Keep the roadmap aligned with actual progress.
- Document known limitations, open questions and unsuccessful experiments when they affect future work.
