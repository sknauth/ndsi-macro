# AP12 — Common architecture for libmacro

Status: proposed architecture for owner review, 2026-12-12. This consolidates the static source analysis through AP11 at ndsi-macro commit `d0b0c07`. It is not an approved API, implementation, license selection, or build baseline. No code changes, builds, hardware tests, or performance measurements were performed for AP12.

## 1. Basis and decision status

Read [README](../../README.md), [ROADMAP](../../ROADMAP.md), [AGENTS](../../AGENTS.md), and the pinned [reference baseline](baseline.md). The six source revisions remain unchanged. The installed binaries in the [inventory](../emulators/inventory.md) are not assumed to be identical to those revisions.

Agreed project constraints:

- Native shared frontend, not a replacement emulation core or a libretro port. Preserve upstream optimizations, standalone operation, and normal dual-screen usability.
- Macro usability on the physical bottom LCD, including essential native menus, file selection and virtual keyboards. Treat the TWiLight Menu++ Macro Mode setting as a read-only default; allow an explicit device-wide libmacro override.
- Common controls and frontend actions, not a universal save-state format. Return to the launcher where supported.
- Validate against independently authored emulators. Establish reproducible unmodified builds before changing reference emulators; verify behavior on hardware.
- Normal quit confirmation must be configurable (LAUNCH-011, explicitly requested by the owner). Both Macro Mode and quit confirmation are device-wide preferences shared by all integrated emulators, with no per-emulator overrides or dedicated configuration UI (owner decision during AP12 review). Disabling it must not skip safe shutdown.
- Preserve licenses and notices, avoid unauthorized repository changes, and seek approval for significant dependencies and architectural decisions. Documentation and code comments remain English.

All specific module names, interfaces, proposed defaults, packaging and sequencing refinements below are recommendations subject to review. Acceptance of an analysis document into Git does not by itself approve every proposed requirement in it.

## 2. Architecture overview

```text
TWiLight Menu++ / standalone loader
       | arguments; read-only Macro preference
       v
Native emulator application (ARM9)
  +-----------------------------------------------------+
  | libmacro: frontend policy and action coordination   |
  |   input / display / config / lifecycle / menu        |
  |                 <-> emulator adapter                |
  |                 <-> native frontend + core          |
  +-----------------------------------------------------+
                  | existing SDK / IPC
                  v
         native ARM7 executable or SDK core
```

Each integrated emulator remains its own NDS application. The diagram is a logical dependency model, not a new process hierarchy or a requirement to replace the ARM7 executable. Start with one emulator-owned adapter and a few small ARM9 modules. A reusable static library or source integration is a candidate once the interface has been demonstrated. No common ROM loader, CPU scheduler, graphics engine, audio engine, filesystem implementation or bootstub is proposed.

| Responsibility | Shared policy | Native adapter / emulator |
| --- | --- | --- |
| Input | Snapshot interpretation, action matching, consumption and transition filtering | Physical sampling ownership, native mapping, release of latched guest inputs |
| Display | Desired physical screen and visible context | Engine/layer routing, backlights, VBlank, VRAM and DMA |
| Menu | Common action model, navigation, focus, confirmations and errors | Resource-safe rendering, native advanced menus and specialist controls |
| Lifecycle | Transition requests, pause ownership, operation coordination | Safe boundaries, guest execution, audio, pending writes, cleanup |
| Persistence | Slot selection, availability and operation feedback | Native format, naming, serializer, SRAM/RTC/media and result reporting |
| Configuration | Global frontend preference resolution; optional future persistence | Native settings and per-game compatibility database; filesystem mounting |
| Launch | Optional launch context and desired quit destination | Native media initialization, filesystem semantics, SDK exit and loader handoff |

## 3. Resource ownership and runtime integration

AP04 and AP06 establish that graphics, audio and input resources are not interchangeable. In particular, StellaDS uses VRAM for audio, GameYob scaling involves both engines and ARM7 DMA, and S8DS/NitroGrafx share frontend code but not identical emulation resources. Keep native ARM7, timer, IRQ, FIFO, DMA, VRAM, cache and clock ownership. Never assume a disabled LCD frees a VRAM bank or engine. Do not introduce an independent key scanner or a second global main loop.

The native loop supplies an existing safe foreground integration point. It may deliver an input snapshot and a host-time reference, receive a filtered input result or frontend request, and process transitions at an emulator-specific safe point. A request made in an IRQ or guest timing-critical callback must be deferred; do not perform blocking UI or filesystem operations there. Distinguish guest frame, host VBlank and main-loop iteration. Measure overhead rather than assuming it is negligible.

The adapter must not require every emulator to render a frame on demand or use the same screen engine. Keep the interface narrow, C-compatible where useful for C/C++/assembly integration, but defer the exact language standard, header, ABI, memory policy and build interface until the first proven patch. Use existing hardware interfaces and preserve cache visibility and alignment of shared buffers.

## 4. Input and display policy

Use a coherent held/pressed/released snapshot from the native input owner. Recognize frontend actions before guest mapping where feasible, and suppress consumed inputs through physical release; release any previously latched guest keys, including virtual keyboard keys. Resolve conflicts with native controls, turbo, paddles, light gun and system shortcuts. Do not choose a default chord until actual mappings and transition behavior are reviewed. Exact/subset matching, precedence, repeats and hold timing are explicit semantics, independent of guest execution speed.

| Context | Macro bottom LCD | Macro top backlight | Native ownership |
| --- | --- | --- | --- |
| Startup / no content | Visible native startup or chooser | Off as early as safely possible | Initialization and media selection |
| Gameplay | Game image | Off | Native renderer, scaling and timing |
| Native menu / Quick Menu | Visible menu | Off | UI resources and transition sequencing |
| Virtual keyboard | Visible keyboard | Off | Touch/guest key matrix and native renderer |
| Error / confirmation | Visible dialog | Off | Safe rendering and pause state |
| Quit handoff | Visible until handoff | Off until handoff | SDK/loader and native cleanup |

When Macro mode is disabled, retain normal native dual-screen behavior. Keep physical LCD routing, engine/layer power, and backlight policy separate. Avoid general engine shutdown and VRAM reallocation. If a feature fundamentally needs two displays, expose its limitation rather than silently breaking it. Never route touch to invisible controls. Validate sleep/wake and launcher backlight handoff separately; no electrical safety or power-savings claim is established by source analysis.

## 5. Lifecycle and pause ownership

Proposed states are conceptual: initializing, no content, running, frontend active, operation pending, quitting, and error/recovery. Sleep and pause ownership are orthogonal; avoid encoding all combinations in a single Boolean or flat enum. A native menu may intentionally run the guest; a shared Quick Menu may require a pause. Distinguish user mute from temporary audio suppression.

An operation request follows: validate availability -> reach native safe boundary -> acquire pause if needed -> filter input -> transition display/audio -> execute action -> report result -> restore appropriate view and release only the pause ownership acquired by this operation. Pause reasons can include shared menu, native submenu, save/load, and system sleep. If the guest was already paused, closing a menu must not start it. Reconcile native unconditional unpause paths before nested menus are enabled. Restore native user audio settings; never treat resume as unconditional unmute. If an operation fails after altering guest state, surface the failure and follow the adapter's recovery semantics rather than claiming rollback or blindly resuming.

Normal quit reaches a safe foreground boundary, preserves the current pause state and asks for confirmation when enabled. After acceptance it finishes required writes under native persistence policy, cleans up and exits through the native SDK. Cancellation restores the prior state. Native menus use the same path as the emulator-wide shortcut. Write failures are reported independently of the confirmation preference. Emergency hardware shutdown is outside ordinary UI policy. Launcher return depends on the loader and must be validated on device. See the [GimliDS M2b implementation](../emulators/gimlids-m2b.md).

## 6. Capability-aware menu and operation interface

Libmacro will provide a shared Quick Menu for Macro and dual-screen operation. The initial entries are **Resume**, **Save State**, **Load State**, **Reset**, **Emulator Menu** and **Quit**. Native menus, specialist controls and persistence formats remain available. **Emulator Menu** hands off to the emulator’s native menu. The shared confirmation dialog belongs to M3b and the GimliDS action adapter to M3c.

The adapter supplies static capabilities and current availability, such as whether content is running, a state is loadable or storage is busy. Menu presentation and dispatch both respect that information. Macro Mode and quit confirmation are resolved centrally at startup. Native specialist actions such as media mounting, the C64 keyboard or Atari peripherals remain in the native frontend. The initial input candidate is **L+R+SELECT** and is subject to [conflict review](input.md#quick-menu-hotkey-candidate). The adapter also reports operation outcomes where the native API exposes them.

Conceptual adapter responsibilities, not an API signature:

- Supply input snapshot and safe execution context, consume recognized inputs, and release latched native inputs.
- Apply requested visible context and restore the appropriate native resources without changing persistent native preferences.
- Acquire/release native pause and restore audio state, preserving any preexisting pause.
- Query available operations and execute them with a meaningful success, failure, busy, unsupported or unknown outcome where applicable.
- Own file paths, state serialization, media loading and pending writes; request native launcher return only where the environment supports it.

Do not implement every callback upfront, create a speculative plugin ABI, require a virtual machine-like interface or a generic render surface. Extract the demonstrated common operations and refine them when the second and independently authored third adapter exposes real differences.

## 7. Configuration proposal (AP09 + AP11)

The manual-only UI decision below describes initial scope. The owner approved the [M4a Global Settings page](../emulators/m4a-global-settings.md) to edit the same device-wide preferences in Quick Menu, with changes applied on relaunch and no writes to TWiLight settings.

Provisional INI at `<resolved device>:/_nds/libmacro/settings.ini` with a schema version. One optional global file serves all integrated emulators on the device; manual editing is sufficient. No per-emulator or per-game variants of Macro Mode or quit confirmation and no dedicated configuration UI for these preferences are required. No parser dependency is selected. Native config files and per-game databases remain authoritative for native settings.

```ini
[meta]
format_version=1

[global]
macro_mode=inherit
confirm_quit=on
```

Macro preference resolution uses explicit global `on` or `off`, then valid TWiLight `SRLOADER/MACRO_MODE`, then built-in off in GimliDS. `inherit` delegates to the next source. The global `confirm_quit=on/off` setting defaults to off and is independent of TWiLight settings. The quit shortcut is **L + R + D-Pad Down + B**, held continuously for two seconds in either screen mode.

TWiLight v27.25.1 reads `sd:/_nds/TWiLightMenu/settings.ini` or uses the flashcard variant when running from flashcard (AP09). Resolve actual mount names after native filesystem initialization. Never write the TWiLight file. Retain the source of each effective preference for diagnostics. A missing libmacro config does not require writing a new file. Read global preferences at startup. No emulator-specific setting or runtime configuration UI is required. Temporary Macro display effects must not leak into native autosaves. Validate schema, bounds, unknown values and malformed input; do not rewrite unknown newer schemas. Preserve working directory. Defer parser choice, duplicate-key policy, multi-device ambiguity and safe write/recovery implementation. FAT replacement is not assumed power-failure atomic.

## 8. Persistence and launcher integration

Preserve native files and semantics: GimliDS, StellaDS, S8DS and NitroGrafx have one regular native state path in the reviewed UI; GameYob and NesDS support 0–9. GameYob suspend is separate. Native persistence is not simply a save-state slot: GameYob load may synchronize restored SRAM to storage, NitroGrafx BRAM is shared, StellaDS SaveKey can be busy, and GimliDS writable media is not rolled back with a snapshot. Use native capability checks and explicitly disclose destructive effects. Do not force a save on every quit. Avoid new save hotkeys until safe boundaries and result reporting are established. Prefer staged writes where feasible, with checked operations and recovery on disposable test data; the existing native paths do not universally provide these guarantees (AP10).

TWiLight v27.25.1 supports `extras/config.<ext>.ini`. Use side-by-side test binaries/configs rather than modifying launcher source or replacing an original binary initially. Stock configs for d64/prg/crt were not found in the reviewed package; inspect actual SD contents before editing. `argv[1]` is the simple native launch case, not a universal contract; extra arguments, device prefixes, spaces and working directory matter. GimliDS currently captures an argument and changes directory but lacks complete automatic loading in the reviewed startup path. Reuse its native CRT/PRG/D64 flows after examining desired media semantics. Defer disk autostart policy. NesDS ARM7 implements L+R+Down+B and can initiate reboot independently of ARM9 cleanup; that is a later integration risk, not a default shared hotkey selection. TWiLight bootstub installation does not establish SDK/ARM7 return behavior on every emulator or loader. See AP11.

## 9. Development sequencing and MVP

Preserve ROADMAP milestone order. The first milestone is not a full libmacro implementation.

| Stage | Scope and exit gate |
| --- | --- |
| M0 — build baseline | Establish pinned GimliDS build first; record compiler/SDK/container digest, source revision, build command and artifact hash. Test unmodified binary on DSi XL. Baseline both SDK families and all six references before their modifications. |
| M1 — design review | Review AP12, reconcile README/ROADMAP with six references and the agreed quit policy; mark only completed source-analysis tasks. UX details and legal review remain open. |
| M2a — native Macro proof | Small GimliDS-only changes: bottom gameplay, native menu/keyboard/chooser reachable, correct touch filtering and release, no conflicting default hotkey, read-only TWiLight default and optional device-wide override, preserve dual-screen behavior. Verify safe backlight handling and repeated transitions. |
| M2b — lifecycle | Integrate native pause/resume and global normal quit policy (both on/off, cancel, write errors); validate native exit and return where supported. No new serializer or slot system. |
| M3a — extract libmacro | Extract the existing policy from GimliDS and verify functional equivalence to M2b. |
| M3b — shared UI | Build the Quick Menu and shared confirmation dialog for both screen modes. |
| M3c — GimliDS adapter | Connect the shared actions to GimliDS’s native operations and menu. |
| M3d — additional adapters | Integrate StellaDS, then independently authored GameYob. Validate BlocksDS separately. |
| M4 — common UX | Refine the shared controls, menu behavior and persistence feedback after the first integrations. |
| M5 — launcher integration | Direct content launch, extension configs, validated path handling, safe return. Native startup/exit prerequisites may be tested in M2; complete direct launch remains M5 unless owner changes roadmap. |
| M6 / M7 | Extend and validate remaining targets; KC85DS as independent native emulator, with early measured prototype allowed in parallel per ROADMAP. |

The initial M2 MVP deliberately does not include a general UI toolkit, replacement renderer, generic serializer, multi-slot expansion, global remapping of native guest controls, custom bootstub, universal SDK build, or KC85 core. These are not requirements for proving Macro behavior. M2b is a proposed staging refinement, not a replacement for M5.

## 10. Repository and build proposal

Keep the existing sibling forks separate. Follow the [integration and verification workflow](../emulators/integration-workflow.md) for upstream-only default branches, dedicated integration branches and preservation of published history. The project repository holds `libmacro/` and the host regressions under `tests/`. The GimliDS ARM9 build compiles the library sources with the emulator toolchain. The emulator supplies key masks, timing, hardware routing, native persistence and a small quit adapter. See the [M3a report](../emulators/gimlids-m3a.md).

Two SDK families remain in scope: devkitARM/libnds (GimliDS, StellaDS, GameYob, NesDS) and BlocksDS/Wonderful (S8DS, NitroGrafx). Build native upstream unchanged first. Evaluate containerized environments against upstream Makefiles and CI; pin actual versions and digests, including recursive submodules where required. Compile reusable code separately for each validated target. Host-side tests should cover pure policy without DS headers where practical. GimliDS has a [pinned reference build](../emulators/gimlids.md#legacy-build-and-repeatability), and host and native build commands should be suitable for future GitHub Actions jobs. Resolve library licensing and compatibility before combining/distributing code. Unresolved S8DS/NitroGrafx and component terms remain blockers for reuse/distribution.

### Accepted M3a architecture decisions

- Emulator integrations will bind to a specific compatible libmacro revision. M3a records paired source commits in the build report. The future mechanism for enforcing the binding in the build is open.
- Keep libmacro's existing implementation in C++. Where an emulator needs to call it from C, expose a narrow C-compatible interface with C linkage and keep C++ types and implementation details private. Choose the surface from actual call sites.
- Keep common frontend hotkey definitions and recognition policy in libmacro as shared behavior is extracted. Keep sampling, native bindings and emulator-specific conflict handling in adapters. The Quick Menu binding remains provisional and requires conflict checks.

The [M3a review record](../emulators/gimlids-m3a.md#accepted-architecture-review) describes the scope of these decisions.

## 11. Validation gates

Choose physical-device cases from the [hardware regression suite](../testing/hardware-regression.md) according to the changes and record the results in the milestone report.

| Gate | Evidence required |
| --- | --- |
| Baseline | Build logs, pinned toolchain and revision, executable hash, real-device behavior, known-good media/settings. |
| Input | Held/released/repeated chords, overlap with native mappings, no stuck guest key, turbo/pause timing, touch only on visible content. |
| Display | Bottom game/menu/keyboard/chooser/error, no top-backlight enable within supported Macro contexts, dual-screen regression check, repeated transitions and wake where applicable. |
| Lifecycle | Prior pause/mute preserved, native audio continuity, nested menu ownership where implemented, quit confirmation on/off/cancel and write failure. |
| Config | Precedence matrix, identical device-wide preferences across integrated emulators, missing/malformed/newer schema, SD/flashcard mount names, no TWiLight writes, no leaked native autosaves. |
| Persistence | Actual state restore and correct native file paths, busy/unsupported operations, failure reporting and preservation of old files where staged writes are implemented. Use copies for destructive tests. |
| Launcher | Actual return destination, bootstub and SDK behavior, standalone/no-argument mode, media/path errors; direct content start when M5 is implemented. |
| Performance | Compare same workload, hardware, runtime mode and settings before/after; record code/RAM size, pacing, responsiveness and audio. No numeric threshold or power improvement claim without baseline. |
| Portability | Independent emulator and both SDK families validated, with no assumption that shared NDS_Shared code proves cross-SDK compatibility. |

Host tests are useful for resolution rules, chord matching, pause ownership and capability/transition logic. Emulator-based tests may supplement them. Real DSi XL Macro validation is essential; an intact dual-screen device is additionally needed to verify normal display behavior and backlight routing. Record unavailable hardware as a limitation. Never treat passing host tests as evidence of correct physical timing, electrical behavior or storage durability.

## 12. Traceability and decisions remaining

| Evidence / requirements | Architecture coverage |
| --- | --- |
| [AP01–03](baseline.md) | Pinned references, native SDKs, licensing/build gates (sections 9–11) |
| [AP04](runtime-architecture.md) | Runtime and hardware ownership (sections 2–3, 5) |
| [AP05](input.md), INPUT-001–008 | Snapshot, mapping, conflicts, touch and release (sections 3–4) |
| [AP06](display.md), DISPLAY-001–010 | Display policy, resource ownership, validation (sections 3–4, 11) |
| [AP07](menus.md), MENU-001–010 | Phased menu model and capability interface (sections 5–6, 9) |
| [AP08](audio.md), AUDIO-001–010 | Native audio and pause ownership (sections 3, 5, 11) |
| [AP09](configuration.md), CONFIG-001–010 | Separate preferences and deterministic resolution (section 7) |
| [AP10](persistent-data.md), SAVE-001–010 | Native serialization, capability and write safety (sections 6, 8, 11) |
| [AP11](launcher-integration.md), LAUNCH-001–011 | Launch, return and configurable safe quit (sections 5, 7–9, 11) |

Open decisions requiring owner review or technical evidence: license; toolchain and exact build integration; initial hotkey and conflict policy; adapter API and rendering backend; final config path, parser, schema and defaults; safe native pause points and error propagation; hardware backlight behavior; direct disk autostart and launcher return semantics; repository/dependency strategy; quantitative acceptance criteria. The architecture proposal does not close these decisions. No upstream code or asset has been copied.

## 13. Next action

Review this proposal. Once approved in principle, start with the unmodified GimliDS build (M0), not with a new libmacro API or a large refactor. Use the resulting hardware baseline to guide small M2 patches, and return to architectural decisions when concrete integration evidence exists. README still lists a third reference as TBD and ROADMAP still contains unchecked tasks and the earlier emulator-override precedence proposal; update them separately with owner approval. Do not mark baseline builds, licensing, UX or implementation complete solely because AP01–AP12 source analysis is documented.
