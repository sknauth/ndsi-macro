# AP06 — Graphics, VRAM and display routing

Status: preliminary static source analysis, 2026-12-12. For pinned revisions, see [baseline.md](baseline.md). Related findings: [runtime-architecture.md](runtime-architecture.md) and [input.md](input.md). No source changes, builds, hardware tests or power measurements were made. The installed binaries in the inventory may differ from the source revisions.

## 1. Hardware model

The DS and DSi have a main (A) and a sub (B) 2D graphics engine, two physical LCDs and 656 KiB of VRAM. LCD routing is independent of graphics engine selection and backlight control. The main engine also supports capture and 3D. The touchscreen remains physically attached to the bottom LCD regardless of engine routing.

Keep these operations distinct:

- LCD routing: `lcdMainOnTop()`, `lcdMainOnBottom()`, `lcdSwap()`.
- Display mode and layer configuration: `REG_DISPCNT`, `REG_DISPCNT_SUB`, background and sprite configuration.
- Engine power: `POWER_2D_A`, `POWER_2D_B`.
- Physical backlight power: `PM_BACKLIGHT_TOP`, `PM_BACKLIGHT_BOTTOM`.
- VRAM bank mapping: `vramSetBank*()` or equivalent register writes.

A routing change does not itself copy a framebuffer or change VRAM allocation. Disabling an engine is not equivalent to disabling a physical backlight. LCDC mapping is a CPU-accessible VRAM mode, not a physical LCD allocation. Do not equate brightness controls with backlight power.

| VRAM banks | Size per bank | Total |
| --- | ---: | ---: |
| A–D | 128 KiB | 512 KiB |
| E | 64 KiB | 64 KiB |
| F–G | 16 KiB | 32 KiB |
| H | 32 KiB | 32 KiB |
| I | 16 KiB | 16 KiB |
| Total | | 656 KiB |

References: [BlocksDS 2D graphics](https://blocksds.skylyrac.net/tutorial/basic/introduction_2d/), [memory map](https://blocksds.skylyrac.net/docs/internal/memory_map/), [video capture](https://blocksds.skylyrac.net/tutorial/advanced/video_capture/), [libnds video API](https://blocksds.skylyrac.net/libnds/video_8h.html), [devkitPro system.h](https://github.com/devkitPro/libnds/blob/master/include/nds/system.h). These hardware/API references are not a verification of the exact SDK versions used by each emulator.

## 2. Initial VRAM mapping comparison

This table describes the reviewed initialization paths, not a complete runtime ownership map. BG = background; OBJ = sprite; LCDC = CPU-accessible bank; — = no active assignment established in the cited initialization code. GameYob and NesDS change graphics configuration at runtime. Never infer that a bank is free from a dash or an LCDC assignment.

| Bank | GimliDS | StellaDS | GameYob | S8DS | NesDS | NitroGrafx |
| --- | --- | --- | --- | --- | --- | --- |
| A | Main BG | Main BG | Main BG | Main BG | Main BG | Main BG |
| B | Main BG | Main BG | Main BG | Main BG | Main BG | Main OBJ |
| C | Sub BG | Sub BG (menu) | Sub BG / ARM7 | Main BG | Main BG | Sub BG |
| D | LCDC | LCDC | LCDC / ARM7 / Main BG | Main BG | Main BG | Main BG |
| E | LCDC | LCDC | Main OBJ | Main OBJ | Main OBJ | — |
| F | LCDC | LCDC | — | LCDC | Disabled at init | LCDC / ext. palette |
| G | LCDC | LCDC | — | LCDC | Disabled at init | LCDC |
| H | LCDC | LCDC | — | Sub BG | Sub BG | — |
| I | LCDC | LCDC | — | Sub OBJ | Disabled at init | Sub OBJ |

NesDS mapping is decoded from `DS_init()` register constants, not from its legacy `NOTES.TXT` (which describes a different layout). Bank G is configured with enable bit clear. Other rows summarize observed assignments; not all transitions or indirect SDK allocations have been traced.

## 3. Emulator findings

### GimliDS — `6673889`

- `init_graphics()` enables both 2D engines, configures main Mode 5 with bitmap BG2/BG3 and alpha blending, and maps A/B to main BG, C to sub BG. The sub engine contains the C64 keyboard and text/status interface.
- D–I are mapped to LCDC. The source explicitly identifies bank I as the SID waveform-table cache. Other LCDC banks must not be assumed available without a full reference audit.
- `MENU_ACTION_LCD_SWAP` invokes `lcdSwap()`, waits two VBlanks and exits the menu. It does not explicitly change backlight or engine power in this branch.
- Touch keyboard and menu are coupled to the sub-engine UI; a simple swap can put them on the missing physical upper LCD. The existing touch handling may still receive input on the physical lower LCD.
- Candidate integration: retain native C64 rendering and keyboard, provide a physical hotkey to reach the keyboard/menu, route B to the bottom LCD for that context, and restore A to bottom for gameplay. Preserve the existing pause/resume and screen scaling behavior. Trace all startup and menu paths before implementation.

Sources: [Display.cpp:415–484](https://github.com/sknauth/GimliDS/blob/6673889/arm9/source/Display.cpp#L415-L484), [mainmenu.cpp:224–228](https://github.com/sknauth/GimliDS/blob/6673889/arm9/source/mainmenu.cpp#L224-L228), [Display.cpp:728–744](https://github.com/sknauth/GimliDS/blob/6673889/arm9/source/Display.cpp#L728-L744), [Display.cpp:830–850](https://github.com/sknauth/GimliDS/blob/6673889/arm9/source/Display.cpp#L830-L850).

### StellaDS — `f8883d3`

- Startup routes main to top. `dsShowScreenEmu()` configures main Mode 5, bank A at `0x06000000`, bank B at `0x06060000` for framebuffers, and an 8-bit bitmap BG3 with affine scaling/offsets. The menu setup maps C to sub BG.
- D–I use LCDC. Screenshots capture into D and use 112 KiB starting at E to back up cartridge work space. TIA audio uses I at `0x068A0000` and `0x068A1000`. See the [runtime ownership audit](../emulators/stellads-integration.md#display-and-hardware-ownership) for modal-rendering constraints.
- L+R+A invokes `lcdSwap()` in the changed-key path. This is a routing change, not a complete Macro power policy.
- Existing touch UI supports controller-specific keypad and paddle modes; physical touch coordinates must not be blindly routed to a hidden native UI.
- Candidate integration: preserve bitmap and DMA paths, existing state machine and controller options; add context-aware routing and explicit Macro backlight policy via adapter. Native touch-controller modes may need a different single-screen UX, not merely a swap.

Sources: [main.cpp:25–32](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/main.cpp#L25-L32), [StellaDS.cpp:243–248](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/StellaDS.cpp#L243-L248), [292–309](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/StellaDS.cpp#L292-L309), [469–471](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/StellaDS.cpp#L469-L471), [1837–1844](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/StellaDS.cpp#L1837-L1844), [TIASound.cpp:137](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/emucore/TIASound.cpp#L137).

### GameYob — `45599fb`

- `updateScreens()` explicitly handles physical `gameScreen`, `singleScreenMode`, menu/file chooser state, and scaled/unscaled rendering. `setupUnscaledScreens()` swaps A and B depending on context and controls display modes and physical backlights. In single-screen mode, it routes the menu or game to the same selected physical LCD.
- With scaling active, A generates the source image, while B displays the scaled image. Bank D receives the captured main output; C and D are mapped to ARM7 around VBlank so ARM7 DMA can transfer the data. ARM9's VCount handler restores C to sub BG and D to LCDC. The console VRAM is overwritten by scaling and must be reinitialized on return.
- A/B are main BG and E is main OBJ in the graphics initialization. D also has a main BG assignment on another graphics path. Do not treat the non-visible engine as redundant while scaling is active.
- The source deliberately delays certain changes by VBlanks to avoid a white flash. `updateScreens(true)` waits for one or two VBlanks according to the rendering path.
- Candidate integration: delegate display transitions to the existing `updateScreens()` policy rather than adding independent register changes. Configure bottom physical screen and single-screen mode, then validate scaling, menu transitions and file chooser. Preserve the ARM7 DMA protocol.

Sources: [console.cpp:64–184](https://github.com/sknauth/GameYob/blob/45599fb/platform/ds/arm9/source/console.cpp#L64-L184), [gbgfx.cpp:410–465](https://github.com/sknauth/GameYob/blob/45599fb/platform/ds/arm9/source/gbgfx.cpp#L410-L465), [501–503](https://github.com/sknauth/GameYob/blob/45599fb/platform/ds/arm9/source/gbgfx.cpp#L501-L503), [755](https://github.com/sknauth/GameYob/blob/45599fb/platform/ds/arm9/source/gbgfx.cpp#L755), [850–905](https://github.com/sknauth/GameYob/blob/45599fb/platform/ds/arm9/source/gbgfx.cpp#L850-L905), [ARM7 main.c:48–60](https://github.com/sknauth/GameYob/blob/45599fb/platform/ds/arm7/source/main.c#L48-L60).

### S8DS — `2a986f7`

- `setupGraphics()` maps all four large banks A–D to main BG, E to main OBJ, F/G to LCDC, H to sub BG and I to sub OBJ. Main Mode 0 uses tile backgrounds, sprites and windows; sub Mode 0 hosts the menu.
- `Gfx.s` directly changes background registers. Preserve native VDP conversion and rendering, including Game Gear-specific rendering paths.
- `NDS_Shared` supplies the menu transitions and existing `MAIN_ON_BOTTOM` and `POWER_SAVE_MENU` policy (see section 4).
- Candidate integration: adapt shared menu transitions without changing rendering allocation or scanline processing. Prefer a shared solution with NitroGrafx, but maintain per-emulator validation.

Sources: [Main.c:175–218](https://github.com/sknauth/S8DS/blob/2a986f7/source/Main.c#L175-L218), [Gfx.s:986–992](https://github.com/sknauth/S8DS/blob/2a986f7/source/Gfx.s#L986-L992), [Main.c:97–108](https://github.com/sknauth/S8DS/blob/2a986f7/source/Main.c#L97-L108).

### NesDS — `73b881b`

- `DS_init()` writes `VRAM_ABCD=0x89819199`, `VRAM_EFG=0x03000082`, `VRAM_HI=0x0081`. Decoding the initial mapping gives main BG banks C, D, B, A at offsets 0–3, E main OBJ, H sub BG. The old notes/comment layout should not override the actual register writes.
- `showconsole()` enables engine B and both backlights, routes main to top and configures sub text backgrounds. It clears `ALLPIXEL`; in that mode the console must reconstruct font and palette data.
- `hideconsole()` uses `SCREENSWAP` to route game to the selected physical LCD and switches off the other backlight in ordinary rendering. Engine B power-off is commented out.
- `ALLPIXELON` restores the special two-screen rendering mode with both backlights enabled and a bitmap on the sub engine. `rescale()` can also alter physical routing based on vertical position in that mode. Lightgun is another special input/display path.
- Candidate integration: reuse console transition functions while adding explicit Macro routing; suppress incompatible two-LCD rendering or provide a separately designed alternative. Keep native normal and software rendering paths intact. Validate screen swap shortcuts, configuration persistence, Lightgun and ALLPIXEL behavior independently.

Sources: [arm9main.c:70–101](https://github.com/sknauth/NesDS/blob/73b881b/arm9/source/arm9main.c#L70-L101), [console.c:70–155](https://github.com/sknauth/NesDS/blob/73b881b/arm9/source/console.c#L70-L155), [misc.c:487–520](https://github.com/sknauth/NesDS/blob/73b881b/arm9/source/misc.c#L487-L520), [menu_func.c:1110–1150](https://github.com/sknauth/NesDS/blob/73b881b/arm9/source/menu_func.c#L1110-L1150), [menu.c:687–710](https://github.com/sknauth/NesDS/blob/73b881b/arm9/source/menu.c#L687-L710).

### NitroGrafx — `38efdbb`

- `setupGraphics()` maps A/D to main BG, B to main OBJ, C to sub BG, F/G to LCDC, I to sub OBJ. The E/H assignment calls are commented out; their full runtime ownership is not established.
- Main Mode 5 uses BG2/BG3, sprites, windows and extended palettes; sub Mode 0 hosts the menu. `Gfx.s` changes bank F from LCDC to an extended palette mapping after palette transfer. This is an example of dynamic bank ownership.
- Same `NDS_Shared` revision as S8DS, with different native VRAM allocation and renderer.
- Candidate integration: share the display policy with S8DS, not the graphics setup or VRAM allocator. Preserve palette transfers and native PCE renderer.

Sources: [Main.c:156–205](https://github.com/sknauth/NitroGrafx/blob/38efdbb/source/Main.c#L156-L205), [Gfx.s:101–119](https://github.com/sknauth/NitroGrafx/blob/38efdbb/source/Gfx.s#L101-L119).

## 4. NDS_Shared — common frontend reference

Both S8DS and NitroGrafx pin `e5983976433169aa4e442507d87db812679ac419`.

`openMenu()` calls the emulator's GUI entry hook, enables engine B and both backlights and routes main to the physical top LCD. `exitUI()` applies `MAIN_ON_BOTTOM`; if `POWER_SAVE_MENU` is enabled it disables engine B and turns off the backlight of the LCD not displaying A. Pause/mute and settings/NVRAM actions are also part of the existing transition.

Consequently, bottom-screen gameplay and power-saving options do not guarantee that the upper backlight remains disabled while the menu is open. The code explicitly requests it be enabled. Actual electrical effects on the modified DSi XL have not been measured. A Macro policy should handle both menu entry and return, not only gameplay.

Source: [EmuMenu.c:237–288](https://github.com/FluBBaOfWard/NDS_Shared/blob/e5983976433169aa4e442507d87db812679ac419/EmuMenu.c#L237-L288).

## 5. Proposed display policy and integration boundary

These are proposals, not approved architecture decisions or an API specification. The library should express desired physical-screen behavior and UI context, while an adapter performs emulator-specific transitions and preserves the native renderer.

| Context | Physical bottom LCD | Physical top backlight | Engine policy |
| --- | --- | --- | --- |
| Normal dual-screen | Existing emulator behavior | Existing emulator behavior | Existing emulator behavior |
| Macro gameplay | Game image | Off | Keep all engines needed by the renderer |
| Macro menu / file chooser | Visible menu | Off | Keep resources needed by transition and UI |
| Macro virtual keyboard | Visible keyboard | Off | Preserve keyboard, input and game state |
| Macro exit | Restore/handoff appropriate launcher state | Launcher policy to be verified | Emulator/launcher-specific cleanup |

Common case: A is game and B is menu; route A to bottom for gameplay, B to bottom for the menu, then A to bottom on return. GameYob scaling is a counterexample to assuming A is always the visible gameplay engine. No universal register sequence is proposed.

| ID | Proposed requirement |
| --- | --- |
| DISPLAY-001 | Keep physical LCD routing, layer/engine enable and backlight policy distinct. |
| DISPLAY-002 | Preserve native renderer and emulator-specific VRAM mappings. |
| DISPLAY-003 | Keep the top backlight off throughout supported Macro contexts, including transitions. |
| DISPLAY-004 | Make essential menus, file chooser and keyboard reachable on the bottom LCD. |
| DISPLAY-005 | Delegate VBlank sequencing, capture and DMA ownership to emulator adapters. |
| DISPLAY-006 | Disable a graphics engine only if the active render and UI paths do not require it. |
| DISPLAY-007 | Coordinate touch routing with the currently visible content (AP05). |
| DISPLAY-008 | Preserve dual-screen behavior when Macro mode is disabled. |
| DISPLAY-009 | Handle incompatible multi-screen modes explicitly and preserve a safe return to launcher. |
| DISPLAY-010 | Measure power and performance rather than infer savings from register changes. |

## 6. Hardware validation plan (not executed)

Establish an unmodified build baseline before modifications. If available, use an intact DS/DSi as an additional reference, because the missing upper LCD on the Macro device cannot visually confirm routing or backlight state.

- Test launch, gameplay, opening and closing menus, file chooser, virtual keyboard, save/load, reset, lid/sleep where applicable, and launcher return.
- Verify the physical bottom display always shows the intended content and no hidden UI consumes gameplay touch input.
- Validate transitions during repeated hotkey presses, scaling/filtering, PAL/NTSC timing, and fast forward; detect flashes, flicker, graphics corruption and audio regressions.
- Verify GameYob scaling and NesDS ALLPIXEL/Lightgun compatibility separately; confirm S8DS and NitroGrafx menu/power-saving combinations.
- Check physical top backlight requests and actual power behavior separately. Use comparable brightness, workload, power supply/battery state and wireless state for current measurements. Do not claim a power or frame-rate improvement before measuring it.
- Validate return to TWiLight Menu++ and ordinary dual-screen operation. The exact launcher display handoff belongs to AP11.

Open work: full runtime VRAM/DMA ownership audit, precise SDK power-control implementation and modified hardware behavior, per-emulator transitions, incompatible dual-screen feature policy, and launcher handoff. No common register ownership or library license is decided here.
