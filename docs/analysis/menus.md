# Menu architecture and navigation (AP07)

Status: preliminary static source analysis, 2026-12-12. For exact reference revisions see [baseline.md](baseline.md). Related findings: [runtime architecture](runtime-architecture.md), [input](input.md), [display](display.md). No code changes, builds or hardware tests were performed. Recommendations are proposals, not accepted architecture decisions.

## 1. Scope and comparison

Distinguish the menu model (items, hierarchy, values, availability), navigation (input, focus, back, repeat), presentation (text, graphics, VRAM), emulator actions, and the menu lifecycle (pause, audio, display, input release). Review the native menu systems before choosing a common frontend.

| Emulator | Model | Navigation | Presentation | Lifecycle |
| --- | --- | --- | --- | --- |
| GimliDS | Numeric action IDs and option tables with direct variable pointers | D-pad, A/B, release waits | Text on native backgrounds | Modal menu called from virtual keyboard path |
| StellaDS | State machine, touch hit regions, option tables | Touch for graphical console; buttons for settings | Native graphics and tile-map text | Startup menu and play-state controls; separate modal screens |
| GameYob | Categories and option callbacks | D-pad, A/B, L/R; repeat and release filter | Platform console | Incremental update; native display transitions |
| S8DS | NDS_Shared Menu/MItem tables, custom draw functions | Buttons and touch | Sub-engine tile maps | Shared GUI loop and menu hooks |
| NesDS | Menu tree, callbacks and rectangular touch buttons | Touch press/release, breadcrumb navigation | Sub-engine console/tile graphics | Incremental state machine and screen switching |
| NitroGrafx | Same NDS_Shared revision as S8DS | Buttons and touch | Sub-engine tile maps | Shared GUI loop and menu hooks |

## 2. GimliDS

- `MenuItem_t` contains a label and numeric action; `MainMenu_t` contains the title, starting row and fixed item array. `MainMenuShow()` draws entries with `DSPrint()`; `MainMenu()` uses a modal loop, wraps selection, skips sentinel/skip entries and dispatches through a switch. B exits; A activates. Release waits are present. [mainmenu.cpp:57–185](https://github.com/sknauth/GimliDS/blob/6673889/arm9/source/mainmenu.cpp#L57-L185), [dispatch and exit](https://github.com/sknauth/GimliDS/blob/6673889/arm9/source/mainmenu.cpp#L185-L306).
- Main actions include game/global configuration, save/load, LCD swap, reset, quit and resume. Save/load and reset behavior is native, not a generic action implementation.
- `options_t` holds a label, value strings, a pointer to a `u8` configuration variable and value count. `Option_Table[2][20]` separates per-game and global options; `GimliDSGameOptions()` handles them. Options include TrueDrive, REU, joystick port, CIA cycles and key mapping. [mainmenu.cpp:691–878](https://github.com/sknauth/GimliDS/blob/6673889/arm9/source/mainmenu.cpp#L691-L878).
- Virtual keyboard path calls pause, `MainMenu()`, `ShowKeyboard()`, resume. [Display.cpp:830–850](https://github.com/sknauth/GimliDS/blob/6673889/arm9/source/Display.cpp#L830-L850). It is important to preserve keyboard and media workflows, and avoid moving modal work into a hardware ISR. AP04 identifies emulated frame processing as a candidate, not a validated new call site.
- Candidate integration: a small shared quick menu at an existing safe frontend boundary, dispatching to native keyboard/options/media and native save/reset operations. Confirm screen restoration and pause ownership before implementing.

## 3. StellaDS

- `dsMainLoop()` switches between menu and gameplay states. `dsWaitOnMenu()` is a modal stylus-driven startup menu with coordinate-based hit regions for quit and cartridge selection. [StellaDS.cpp:1080–1117](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/StellaDS.cpp#L1080-L1117), [state machine:1323–1369](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/StellaDS.cpp#L1323-L1369).
- `dsPrintValue()` writes text to a background map. The native frontend has graphics for console controls, paddles, keypads and instructions. The gameplay input path includes controller-dependent touch regions; these are not generic menu buttons. [text renderer](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/StellaDS.cpp#L1120-L1145), [gameplay control path](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/StellaDS.cpp#L1590-L1767).
- `Game_Option_Table[2][20]` and `options_t` describe paged settings, direct variable pointers, enumerations and signed/unsigned numeric adjustments. Native apply/save semantics must remain intact. [config.cpp:187–383](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/config.cpp#L187-L383).
- Candidate integration: invoke common actions through the native play-state frontend; retain virtual controllers, cartridge chooser and advanced settings. Do not equate the startup menu with the in-game control panel.

## 4. GameYob

- `MenuOption` contains name, `void (*function)(int)`, possible values, default selection, platform flags, enabled state and current selection. `SubMenu` holds a category and option array. Categories include ROM, Settings, Display, GB Modes, Debug, Sound Channels and Linking. [menu.cpp:383–495](https://github.com/sknauth/GameYob/blob/45599fb/platform/common/menu.cpp#L383-L495).
- `updateMenu()` handles focus, directional repeat, value changes via callbacks, A activation for action items, B close and L/R category navigation. `forceReleaseKey()` suppresses A/B across transitions; redraw is scheduled at VBlank. A custom submenu update callback can take over navigation. [menu.cpp:704–788](https://github.com/sknauth/GameYob/blob/45599fb/platform/common/menu.cpp#L704-L788).
- `displayMenu()` checks camera/rumble availability, calls `updateScreens()` and schedules redraw. `closeMenu()` clears the console and unpauses; callers may need to update the screens. Native pause behavior depends on the opening context (AP05). [menu.cpp:515–541](https://github.com/sknauth/GameYob/blob/45599fb/platform/common/menu.cpp#L515-L541), [menu.h](https://github.com/sknauth/GameYob/blob/45599fb/platform/common/include/menu.h).
- `startFileChooser()` has its own lifecycle, state and navigation. [filechooser.cpp:221–492](https://github.com/sknauth/GameYob/blob/45599fb/platform/common/filechooser.cpp#L221-L492). Preserve file chooser, camera, printer, linking and platform-specific features.
- Candidate integration: adapt `displayMenu()` / `closeMenu()` and native actions; avoid a second independent menu state or redundant screen updates. The common/platform separation is a useful reference, not a dependency decision.

## 5. NesDS

- `menu_item` combines label, geometry, type, child pointer and callback. `menu_unit` holds title, child count, entry callback and item array. `button` represents rendered interactive rectangles. [menu.h:1–25](https://github.com/sknauth/NesDS/blob/73b881b/arm9/include/menu.h#L1-L25).
- `menu_array[16]`, `menu_depth`, `menu_stat` and `menu_func` maintain hierarchy and custom screens. `do_menu()` processes gestures, touch and state transitions incrementally; it suppresses menu activation during lightgun use. [menu.c:679–760](https://github.com/sknauth/NesDS/blob/73b881b/arm9/source/menu.c#L679-L760).
- On touch release, breadcrumb buttons can return to an ancestor or close the menu; content buttons enter a child or invoke a callback. [menu.c:762–827](https://github.com/sknauth/NesDS/blob/73b881b/arm9/source/menu.c#L762-L827). Touch handling and display routing are coupled to console visibility (AP06).
- Existing specialist screens include cheats, FDS, barcode, wireless multiplayer, display options and shortcut/gesture editing. Preserve them; common button navigation should not be assumed to exist for every native screen.
- Candidate integration: add a common button-accessible entry at the existing `do_shortcuts()` / `do_menu()` boundary, with native console and gesture ownership delegated. Investigate continued emulation while menus are open before promising pause semantics.

## 6. NDS_Shared: one menu engine, two native frontends

Both S8DS and NitroGrafx pin `e5983976433169aa4e442507d87db812679ac419`. `MItem` holds a text label, an action callback and an optional secondary text callback. `Menu` holds a header, draw callback, item count and pointer to items. [EmuMenu.h:1–36](https://github.com/FluBBaOfWard/NDS_Shared/blob/e598397/EmuMenu.h#L1-L36).

The shared engine provides tab navigation, hierarchy, remembered selection, touch hit testing, D-pad repeat, tile-map text, scrolling and custom drawing. Touch on an already selected row activates it; touching another row selects it. [navigation stack](https://github.com/FluBBaOfWard/NDS_Shared/blob/e598397/EmuMenu.c#L194-L236), [input and touch](https://github.com/FluBBaOfWard/NDS_Shared/blob/e598397/EmuMenu.c#L290-L425).

`guiRunLoop()` integrates with the native main loop. `openMenu()` / `exitUI()` also own screen power/routing, optional pause, mute, NVRAM and settings behavior. [lifecycle](https://github.com/FluBBaOfWard/NDS_Shared/blob/e598397/EmuMenu.c#L237-L288). These side effects must be coordinated with any new frontend.

| Shared concept | S8DS-specific examples | NitroGrafx-specific examples |
| --- | --- | --- |
| File/media | Game, IPS patches, NVRAM | HuCard, CD-ROM |
| Controller settings | SMS/MD pad modes, Select reset | MultiTap, 3/6-button layouts |
| Display settings | GG upscaler, border, perfect sprites | Y offset, YCbCr output |
| Machine settings | BIOS, YM2413, DIP switches | Region, machine, BIOS, sprite collision |
| Common settings | Power save, bottom LCD, autopause | Power save, bottom LCD, autopause |

Sources: [S8DS Gui.c:118–237](https://github.com/sknauth/S8DS/blob/2a986f7/source/Gui.c#L118-L237), [NitroGrafx Gui.c:55–133](https://github.com/sknauth/NitroGrafx/blob/38efdbb/source/Gui.c#L55-L133).

Reuse assessment: NDS_Shared is a real example of a shared menu engine and is MIT-licensed at the reviewed revision (see baseline). It is not a standalone UI toolkit: `EmuMenu.c` directly includes parent emulator headers (`Main.h`, `Gui.h`, `FileHandling.h`, `Gfx.h`, `io.h`, `Sound.h`), accesses globals and native functions, and expects a global `menus[]`. [includes](https://github.com/FluBBaOfWard/NDS_Shared/blob/e598397/EmuMenu.c#L1-L22). Its renderer assumes a specific tile-map setup. A direct adoption across both SDK families is not verified. Do not import code or assets until the remaining license and dependency checks are completed.

## 7. Architecture options (proposal)

| Option | Benefits | Trade-offs |
| --- | --- | --- |
| Adapt native menus only | Minimal integration, preserves native UX and resources | No consistent common menu layout; existing touch-only paths remain |
| Shared quick menu plus native advanced menus | Consistent frequent actions; preserves specialist functions and native formats | Requires a renderer/backend and explicit lifecycle handover |
| Replace all menus with a shared system | Maximum visual consistency | Highest migration effort; risk of feature loss and VRAM/timing regressions |

The selected approach is a shared Quick Menu for Macro and dual-screen modes alongside the native menus. Its initial actions are **Resume**, **Save State**, **Load State**, **Reset**, **Emulator Menu** and **Quit**. Each action depends on the emulator’s capabilities and current state. **Emulator Menu** keeps native specialist operations reachable, and state actions use the existing persistence formats. See the [M3 steps](../../ROADMAP.md#m3--shared-native-frontend-library-libmacro).

Potential common actions: Resume, Reset (confirmation), Save State, Load State, Controls/Hotkeys, Display/Macro, Advanced/native menu, Quit to Launcher (confirmation and native persistence). Show/enable only supported actions; game/media-specific operations remain native. Slot selection and error reporting require native capability/semantics checks. No common serialization or default hotkeys are selected here.

## 8. Proposed requirements

- MENU-001: Separate menu model, navigation, presentation and native action callbacks.
- MENU-002: Provide consistent button navigation, back/resume and visible focus.
- MENU-003: Preserve optional touch navigation where visible and appropriate.
- MENU-004: Support native advanced menus and specialist controls without duplicating them.
- MENU-005: Expose capability/availability and current values; disabled actions must not execute.
- MENU-006: Coordinate pause, audio, input release and display routing via adapter lifecycle.
- MENU-007: Keep the top backlight off in Macro mode; preserve dual-screen behavior outside it.
- MENU-008: Do not assume fixed VRAM, DMA, timer or interrupt ownership.
- MENU-009: Handle confirmations, failures and return from native dialogs explicitly.
- MENU-010: Avoid blocking operations in IRQ context; preserve native timing and rendering.

## 9. Validation and open questions

On an unmodified-build baseline followed by a minimal GimliDS integration, verify repeated open/close, button release filtering, focus/back, virtual keyboard and media chooser return, save/load failure paths, reset/quit confirmation, audio pause/resume, both display modes, and top-backlight state throughout transitions. Later validate GameYob scaled/unscaled paths, NesDS touch/lightgun and NDS_Shared pause/power-save combinations. Measure memory, code size and performance before selecting a renderer.

Open: exact safe lifecycle hooks, native menu cancellation/return behavior, rendering backend resource requirements, save/quit semantics, nested dialog policies, SDK portability, licenses and font/asset reuse. AP08 will examine audio and pause/resume in detail. AP12 will consolidate the architecture decisions. No upstream or fork repository was modified by this analysis.
