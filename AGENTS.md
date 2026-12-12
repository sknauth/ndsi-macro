# Development guidelines for AI agents and contributors

## Purpose

This project is a learning environment for embedded development and AI-assisted software engineering. Favor understandable, verifiable changes over rapid feature generation. The project owner makes architectural decisions and performs hardware validation; AI agents assist with research, implementation, review and debugging.

Read `README.md` and `ROADMAP.md` before starting work. Preserve agreed project goals and scope.

## Workflow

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
- Design for more than one upstream author. Validate abstractions against independently developed emulators.
- Support Macro Mode and normal dual-screen operation. Keep standalone use possible.
- Treat TWiLight Menu++ Macro Mode as a default, with read-only configuration access. Support explicit overrides and sensible fallback behavior; verify version-specific details.
- Do not impose a common save-state format on different emulators. Expose emulator-specific capabilities through appropriate interfaces.
- Avoid speculative APIs and unnecessary abstraction. Extract shared functionality from demonstrated integration needs.
- For KC85DS, maintain a separation between the emulated system and the native frontend. Consider existing components rather than automatically reimplementing them.

## Embedded development and verification

- Prefer documented hardware and SDK interfaces; verify register use and timing assumptions.
- Consider ARM9/ARM7 responsibilities, memory limits, VRAM, DMA, alignment and resource ownership where relevant.
- Establish reproducible, unmodified upstream builds before patching reference emulators.
- Measure performance on real hardware before claiming full speed or no regressions. Record hardware, build revision, settings and measurement method.
- Use host-side tests and emulator-based tests where useful, but do not treat them as substitutes for physical-device validation.
- Check hotkey conflicts, input state transitions, touch routing, menu visibility, startup and return-to-launcher behavior where applicable.
- Report exactly what was built, tested or not tested. Never fabricate results.

## Upstream and licensing

- Record source URLs, upstream revisions and license terms before importing code.
- Verify compatibility before combining or redistributing code. Preserve copyright and license notices.
- Keep changes suitable for upstream review where feasible, and distinguish local integration from upstream fixes.
- Do not commit proprietary ROMs, firmware, BIOS dumps, credentials or other material without appropriate redistribution rights.

## Documentation

- Record significant architectural decisions, alternatives, constraints and rationale.
- Keep the roadmap aligned with actual progress.
- Document known limitations, open questions and unsuccessful experiments when they affect future work.
