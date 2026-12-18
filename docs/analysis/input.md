# Input handling and hotkeys

Status: AP05 preliminary static source review, 2026-12-12. Reference revisions are those in [baseline.md](baseline.md). No code changes, builds, or hardware tests were performed. Observations from [inventory.md](../emulators/inventory.md) refer to installed binaries, which may differ from the source revisions. This document proposes requirements, not an API or final button assignments.

## Input model

Separate the physical input snapshot, emulated controller/keyboard input, and native frontend actions. A held key is a level; a press or release is a transition. In libnds terminology, `keysHeld()` reports held keys, `keysDown()` newly pressed keys, and `keysUp()` released keys relative to scans. `keysDownRepeat()` supports repeat behavior. A second scan can change the transition history, so a new library should not independently scan keys without establishing who owns sampling. The precise semantics of `keysCurrent()` and SDK-specific input handling should be verified before implementation.

The input update cadence is emulator-specific. An emulated frame, a host VBlank and a main-loop iteration are not necessarily equivalent, especially during fast-forward, pause, or rewind.

## Comparative overview

| Emulator | Physical input and dispatch | Game mapping | Frontend actions |
| --- | --- | --- | --- |
| GimliDS | `C64::VBlank`, `PollKeyboard`, `poll_joystick` | Configurable C64 keyboard/joystick assignments | Hard-coded shoulder combinations, touch keyboard/menu |
| StellaDS | `dsMainLoop`, `scanKeys`, `keysCurrent` | Per-controller/per-cartridge event mapping | Hard-coded shoulder combinations and touch controls |
| GameYob | `inputUpdateVBlank`, `mgr_updateVBlank` | Configurable function masks and profiles | Mapped actions, key transitions, forced release |
| S8DS | NDS_Shared `getInput`, local `convertInput` | Machine-specific assembly mapping, controller options | L+R menu action bit; common menu navigation |
| NesDS | `IPC_KEYS`, `do_shortcuts`, `touch_update`, `do_menu` | Assembly controller mapping, swap/autofire/player options | Configurable chord masks and gestures, loop-count cooldown |
| NitroGrafx | NDS_Shared `getInput`, local `convertInput` | Controller-layout-dependent masks | Menu chord depends on controller layout |

## GimliDS

- `C64::VBlank()` scans keys, updates the keyboard feed buffer, calls `PollKeyboard()` and updates both CIA joystick inputs. `PollKeyboard()` also scans keys. Do not insert another scan or assume one scan per emulated frame without tracing the call order.
- `poll_joystick()` reads `keysHeld()` and translates configurable bindings into C64 joystick or keyboard actions. L+R enables turbo/warp; R plus D-pad changes offsets; L plus D-pad changes scaling. The shoulder actions are evaluated after game mapping. This is a conflict candidate, not a measured input leak.
- `PollKeyboard()` uses `m_tpActive` and `lastc64key` to handle touch onset and C64 key release. Touching the menu area invokes `Pause()`, `MainMenu()`, `ShowKeyboard()`, `Resume()`. The C64 key matrix must be released correctly when routing changes; dropping all touch processing can otherwise suppress release handling.
- `MainMenu()` uses release-wait loops and held-key navigation. Its LCD swap is a menu action, not an independent hardware hotkey in the reviewed path.

Sources: [C64.cpp, 1039–1080](https://github.com/sknauth/GimliDS/blob/6673889/arm9/source/C64.cpp#L1039-L1080), [C64.cpp, 1123–1360](https://github.com/sknauth/GimliDS/blob/6673889/arm9/source/C64.cpp#L1123-L1360), [Display.cpp, 695–850](https://github.com/sknauth/GimliDS/blob/6673889/arm9/source/Display.cpp#L695-L850), [mainmenu.cpp, 140–310](https://github.com/sknauth/GimliDS/blob/6673889/arm9/source/mainmenu.cpp#L140-L310).

Candidate integration: a consistent input snapshot and frontend action dispatch near the existing emulated-frame boundary. Preserve virtual keyboard, joystick mapping, key matrix release and current menu lifecycle. Exact sampling ownership and pause boundary remain open.

## StellaDS

- `dsMainLoop()` scans input and translates it into Stella events according to cartridge controller type. L/R may be fire buttons for dual joysticks or paddles, not just frontend modifiers. Touch is used by paddles and keypad controllers as well as native UI.
- L/R plus directional keys adjust display offsets/scaling in applicable modes. L+R+Y triggers a screenshot after a counter threshold, except for the excluded controller type. L+R+A calls `lcdSwap()` when the entire key mask changes, rather than only when that chord becomes active. A change to another held key while the chord remains pressed could retrigger it; verify on hardware.
- The reviewed code maps controller events before the later LCD-swap check. A shared frontend should explicitly decide whether to consume matched keys instead of assuming existing actions suppress controller events.

Sources: [StellaDS.cpp, 1408–1767](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/StellaDS.cpp#L1408-L1767), [StellaDS.cpp, 1804–1845](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/StellaDS.cpp#L1804-L1845), [StellaDS.cpp, 1887–1905](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/StellaDS.cpp#L1887-L1905).

Candidate integration: before controller-event mapping, respecting active controller type. Do not globally disable touch without preserving emulated touch-driven controls in applicable views.

## GameYob

- `inputUpdateVBlank()` snapshots held input, tracks the previous state, filters `keysForceReleased` and decrements repeat timers only when the DS frame counter changes.
- `keyJustPressed(mask)` tests whether any bit in the mask newly became pressed. This is not a general all-keys chord recognizer.
- `forceReleaseKey(mask)` clears the effective pressed bits and suppresses them until physical release. The menu-opening path calls it with all bits; the menu confirmation/back paths suppress their mapped buttons as well. This is a useful reference for menu transition isolation. It does not by itself undo controller state already written earlier in the update.
- `loadKeyConfig()` builds function masks from configurable per-button assignments. In the reviewed DS default, R maps to Menu and L to Fast Forward. Either a configured menu function or touch can open the menu. In single-screen mode, the menu-opening path pauses emulation.
- The installed binary was observed to use L+R for menu entry and was recorded as having no configurable controls. The reviewed source differs; establish the tested binary revision/configuration before reconciling those observations.

Sources: [inputhelper.cpp, 64–110](https://github.com/sknauth/GameYob/blob/45599fb/platform/ds/arm9/source/inputhelper.cpp#L64-L110), [config.cpp, 135–183](https://github.com/sknauth/GameYob/blob/45599fb/platform/common/config.cpp#L135-L183), [gbmanager.cpp, 297–385](https://github.com/sknauth/GameYob/blob/45599fb/platform/common/gbmanager.cpp#L297-L385), [menu.cpp, 753–763](https://github.com/sknauth/GameYob/blob/45599fb/platform/common/menu.cpp#L753-L763).

Candidate integration: the existing input helper and manager boundary. Reuse the concept of forced release, not necessarily its exact implementation.

## S8DS and NDS_Shared

- `getInput()` calls emulator-local `convertInput(keysHeld())` and stores the result in `EMUinput`. It returns newly pressed action keys and repeating directional keys for menu navigation. `nullUI()` opens the menu when the logical `KEY_OPEN_MENU` bit is set.
- `getMenuInput()` applies touch and directional selection. `subUI()` dispatches A (select), B (back), and L/R (menu tabs).
- S8DS `convertInput` sets the menu action bit when both L and R are held, even if additional keys are also held. The original physical bits are retained in the returned mask. `refreshEMUjoypads` maps the mask to the active machine's controller, including autofire and A/B swap. Some machine mappings use shoulder buttons as game inputs.
- The sampled `getInput()` routine does not call `scanKeys()` itself. The actual SDK and sampling ownership must be traced before introducing a second scanner. Menu opening is level-based in the reviewed function; do not assume one-shot behavior or full input consumption.

Sources: [NDS_Shared EmuMenu.c, 290–350](https://github.com/FluBBaOfWard/NDS_Shared/blob/e598397/EmuMenu.c#L290-L350), [S8DS io.s, 424–454](https://github.com/sknauth/S8DS/blob/2a986f7/source/io.s#L424-L454), [io.s, 522–614](https://github.com/sknauth/S8DS/blob/2a986f7/source/io.s#L522-L614).

Candidate integration: existing NDS_Shared/local input conversion boundary, without requiring the emulation cores to change their native input encoding.

## NesDS

- ARM9 scans keys and writes `IPC_KEYS`; shortcuts are handled before touch/menu, multiplayer and `play()`. Assembly `refreshNESjoypads` also reads `IPC_KEYS` for game input, with fixed mapping variants, A/B swap, autofire and player enable flags. This is not proof of arbitrary physical-to-game-button remapping in the reviewed code, despite the inventory description of fully configurable controls.
- `shortcuts_tbl` stores per-action physical key masks; `gestures_tbl` stores gesture definitions. `time_tbl` provides per-action thresholds and `container_tbl` chooses exact-mask matching or subset matching. A single shared counter increments on every `do_shortcuts()` call and resets when an action fires. It is not a continuous-hold timer and does not guarantee one activation per press; repeated activation and timing changes at different loop speeds are possible.
- In this revision, fast-forward and rewind use subset matching. Other actions use exact matching or a pending gesture. `do_shortcuts()` does not remove matched bits from `IPC_KEYS` in the reviewed function, so game input overlap remains a concern.
- The shortcut editor toggles individual bits, can clear assignments, and accepts gesture definitions. `do_quickf()` dispatches save/load, ROM selection, display adjustments, FDS disk operations, screen swap, fast-forward and rewind. `menu_func.c` persists shortcut settings in `nesDS.ini`.
- Touch coordinates/state feed menu and gesture handling, and light-gun mode bypasses ordinary menu handling. The quit chord L+R+Down+B is a hardware-test observation; its exact implementation (including potential SDK/launcher handling) has not yet been located in the inspected ARM9 paths and is deferred to AP11.

Sources: [arm9main.c, 168–225](https://github.com/sknauth/NesDS/blob/73b881b/arm9/source/arm9main.c#L168-L225), [misc.c, 275–450](https://github.com/sknauth/NesDS/blob/73b881b/arm9/source/misc.c#L275-L450), [io.s, 51–115](https://github.com/sknauth/NesDS/blob/73b881b/arm9/source/io.s#L51-L115), [menu_func.c, 1009–1108](https://github.com/sknauth/NesDS/blob/73b881b/arm9/source/menu_func.c#L1009-L1108), [menu_func.c, 1215–1243](https://github.com/sknauth/NesDS/blob/73b881b/arm9/source/menu_func.c#L1215-L1243), [menu.c, 687–710](https://github.com/sknauth/NesDS/blob/73b881b/arm9/source/menu.c#L687-L710).

Candidate integration: shortcut dispatch before game mapping, with explicit raw and effective input ownership; preserve gesture/light-gun and multiplayer behavior.

## NitroGrafx

- Uses the exact same NDS_Shared revision as S8DS, but implements its own `setJoyMapping`, `convertInput` and `refreshEMUjoypads` in assembly.
- `setJoyMapping()` uses the controller layout index: layouts 0/1 use L+R to open the menu; layouts 2/3 use L+Select. The menu labels are 3 Button, 3 Button alt, 6 Button, 6 Button alt. L/R scrolling is disabled in the latter layouts, where shoulder buttons can be used as PC Engine controller buttons.
- `convertInput()` adds frontend action bits to the physical mask. Game mapping continues to use controller-specific masks. Like S8DS, this is a useful example of shared frontend behavior with local input policy, not proof of complete chord consumption.

Sources: [io.s, 91–175](https://github.com/sknauth/NitroGrafx/blob/38efdbb/source/io.s#L91-L175), [io.s, 406–448](https://github.com/sknauth/NitroGrafx/blob/38efdbb/source/io.s#L406-L448), [Gui.c, 136 and 288–299](https://github.com/sknauth/NitroGrafx/blob/38efdbb/source/Gui.c#L288-L299).

Candidate integration: reuse the shared/local input boundary and support active controller capabilities when resolving hotkeys.

## Candidate requirements for libmacro (not yet approved)

| ID | Requirement |
| --- | --- |
| INPUT-001 | Keep a coherent physical snapshot and derive held/pressed/released information without introducing conflicting scans. |
| INPUT-002 | Distinguish frontend actions from emulated input; allow explicit consumption of recognized chords. |
| INPUT-003 | Define exact vs subset matching, chord precedence and one-shot vs hold vs repeat semantics per action. |
| INPUT-004 | Suppress relevant inputs across menu transitions until physical release; clear emulator-side latched inputs as needed. |
| INPUT-005 | Detect conflicts with controller profiles, emulator-specific actions and launcher shortcuts; do not silently override existing behavior. |
| INPUT-006 | Preserve virtual keyboards, paddles, light guns and other touch features when their view/mode requires them. Suppress invisible UI touch targets in Macro gameplay. |
| INPUT-007 | Define hold/repeat timing independent of emulation speed, using an appropriate existing time source. |
| INPUT-008 | Preserve the emulator's native controller mapping, fast-forward behavior and runtime ownership; delegate system-specific operations to the adapter. |

A minimal conceptual flow is physical snapshot -> frontend action resolution -> effective game input -> existing emulator mapping. This is a proposed ordering, not a fixed API. Touch routing additionally depends on visible view and emulator capabilities. Menu state and release handling are explicit transitions, not just LCD swaps.

### Chord ambiguity

An exact mask requires no additional held bits; a subset mask permits extra keys. Neither alone resolves overlapping chords: L+R may fire before L+R+A is completed. A design must decide whether to defer shorter chords, use a modifier, choose non-overlapping defaults, or apply another explicit policy. Delaying game input has a latency cost; do not select a global delay without measurement. Do not assume L+R is available in all controller modes. The Quick Menu candidate remains provisional.

## Quick Menu hotkey candidate

**L+R+SELECT** is the provisional global Quick Menu binding for M3. Before activating it, evaluate native actions and profiles and give a matched chord one explicit dispatch path. Verify simultaneous and sequential presses, partial chords and release order alongside M2a's L+START display shortcut and M2b's held L+R+Down+B quit shortcut.

GimliDS enables this candidate in M3b. A fresh SELECT edge with both shoulders held opens the Quick Menu. Other held physical buttons veto the match, while touch may still be held. A matched sample is consumed before native dispatch. SELECT pressed before the shoulders retains its native action, and L+R can run Turbo up to the sample that completes the chord. The native quit path takes precedence when a quit request is already pending. The [M3b report](../emulators/gimlids-m3b.md) defines the hardware acceptance scope.

| Emulator | Existing inputs to check |
| --- | --- |
| GimliDS | L+R Turbo and SELECT for joystick-port swap or Turrican-specific input. The full Quick Menu chord must suppress these actions when matched. |
| StellaDS | SELECT may reach the Atari console. L/R may be controller inputs. L+R+A and L+R+Y already serve screen swap and screenshots. |
| GameYob | Default DS assignments include R for native menu and L for fast-forward, with configurable profiles. ARM7 also checks L+R+START+SELECT. Check any precedence involving the extra START key before enabling the candidate. |

## Validation plan

- Single press, long hold, release, re-press; change unrelated held keys while a chord remains active.
- Chords pressed simultaneously and sequentially; overlapping and extra-key combinations; verify action count and game input effects.
- Enter/leave menus while holding buttons or touching the screen; verify no stuck emulated keyboard keys or accidental game actions.
- Test all supported controller layouts, including six-button PC Engine, Atari paddles/keypads, C64 keyboard and NES light gun where applicable.
- Compare normal speed, fast-forward, rewind and pause; distinguish host time from emulated time.
- Test normal dual-screen mode and Macro mode; verify all visible/hidden touch targets and launcher exit separately.
- Establish baseline builds before modifications and measure regressions on physical hardware.

## Open questions and next steps

Sampling ownership in BlocksDS and legacy libnds paths, exact launcher quit handling, complete controller mappings and source/binary mismatches need additional verification. M3a extracts the existing M2 shortcuts. Activation and conflict handling for the Quick Menu candidate remain future work. Proceed to AP06 (graphics, VRAM and display routing), then AP07 (menu lifecycle), before finalizing shared input/display policy.
