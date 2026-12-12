# AP09 — Configuration management

Status: preliminary static source analysis, pending review. References use the emulator revisions established in `baseline.md`. No builds, hardware tests, source imports, or repository changes were performed. The proposed libmacro configuration is not an approved specification.

## 1. Scope and configuration ownership

Separate three concerns: native emulator settings (including game compatibility and hardware-specific controls), libmacro frontend policy (hotkeys, menu and display policy), and launcher settings (read-only defaults). Do not replace native formats or assume that a settings structure is portable between SDKs or versions. Save states and battery-backed data are covered by AP10.

## 2. Native configuration comparison

| Emulator | Location | Format | Scope |
| --- | --- | --- | --- |
| GimliDS | `/data/GimliDS.DAT` | Versioned binary global data and LZAV-compressed game records | Global and per-game |
| StellaDS | `/data/StellaDS.DAT` | Versioned binary database | Global and per-ROM |
| GameYob | `/gameyobds.ini` on DS | Text INI | Global and named control profiles |
| S8DS | `s8ds/settings.cfg` in resolved folder | Binary ConfigData | Global |
| NesDS | `nesDS.ini` in first matching search directory | Text INI (minIni) | Global |
| NitroGrafx | `nitrografx/settings.cfg` in resolved folder | Binary ConfigData | Global |

Paths beginning with `/` refer to the active filesystem root; device names and mount availability vary by SDK and launch environment. The S8DS/NitroGrafx locations are not fixed absolute paths.

### GimliDS — compressed per-game database

`MAX_CONFIGS` is 2500 and `CONFIG_VERSION` is `0x000D`. `SaveConfig()` writes a 16-bit version, the native global configuration structure, a compressed length, and the LZAV-compressed `AllConfigs` array. The saved per-game record is keyed by `game_crc` / `file_crc`, not by filename alone. `FindConfig()` starts with defaults derived in part from global settings, applies internal filename-keyword compatibility rules (TrueDrive and cycle adjustments), then replaces the current game record with a matching saved record. Game-specific compatibility and input mapping must remain native. A missing file or version mismatch triggers database initialization and a write of defaults. This is not a migration mechanism. The reviewed load path does not check the decompressor return value; bounds/error handling and full-database behavior need separate testing before changing it.

Sources: [mainmenu.h](https://github.com/sknauth/GimliDS/blob/6673889/arm9/source/mainmenu.h#L1-L5), [mainmenu.cpp: defaults](https://github.com/sknauth/GimliDS/blob/6673889/arm9/source/mainmenu.cpp#L373-L426), [save/load](https://github.com/sknauth/GimliDS/blob/6673889/arm9/source/mainmenu.cpp#L481-L591), [FindConfig](https://github.com/sknauth/GimliDS/blob/6673889/arm9/source/mainmenu.cpp#L625-L683).

### StellaDS — ROM MD5 database

`MAX_CONFIGS` is 1300 and `CONFIG_VER` is `0x000D`. `SaveConfig()` writes the complete `AllConfig_t` structure, including global settings, cart records and a field named `crc32`. The calculation in the reviewed implementation is a sum of bytes, not a polynomial CRC32. The load path reads the structure and checks the version, but does not validate the read count or checksum there. Missing/incompatible files are initialized and rewritten. ROM MD5 identifies saved records. `Cartridge::autodetectType()` first establishes defaults, prefers a matching saved record, otherwise consults the internal database. Even with a saved record, it refreshes non-user-configurable `gameID` and `special` fields from the internal database when matched. Additional machine-specific adjustments follow. Retain the native resolution logic and format.

Sources: [config.h](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/config.h), [config.cpp: save](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/config.cpp#L41-L100), [load](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/config.cpp#L146-L180), [Cart.cpp](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/emucore/Cart.cpp#L2434-L2505).

### GameYob — text configuration and profiles

`readConfigFile()` reads `/gameyobds.ini` (relative on SDL), dispatching sections to parser functions. `[general]` stores paths; `[console]` uses named menu options with integer selections; `[controls]` stores named key profiles and the selected profile index. `controlsCheckConfig()` supplies a default profile and resets an out-of-range selected index. A missing configuration triggers `writeConfigFile()`, which regenerates the known sections. There is no explicit format version in the reviewed reader/writer. The writer is not designed to preserve arbitrary extra sections or comments. Do not embed libmacro settings in this file. The menu names are configuration keys and should not be renamed casually.

Sources: [config.cpp: paths and parsing](https://github.com/sknauth/GameYob/blob/45599fb/platform/common/config.cpp#L18-L123), [profiles](https://github.com/sknauth/GameYob/blob/45599fb/platform/common/config.cpp#L130-L250), [menu.cpp: serialization](https://github.com/sknauth/GameYob/blob/45599fb/platform/common/menu.cpp#L865-L886).

### S8DS and NitroGrafx — similar but distinct binary files

Both call `findFolder()` from NDS_Shared, first attempting a relative directory, then `/data/<folder>` and `/<folder>` from the filesystem root. This helper changes the process working directory. Both initialize defaults, load native `ConfigData`, apply bitfields, and write a `cfg` magic marker. S8DS requires the exact structure size; NitroGrafx accepts at least `sizeof(ConfigData)-FILEPATH_MAX_LENGTH` bytes with a matching magic string. Do not interpret that as general compatibility across releases. Neither reviewed path shows an explicit format version. Both remove transient speed bits on loading/saving. S8DS validates some display/upscaler selections; NitroGrafx applies its own controller mapping. NitroGrafx clears `settingsChanged` after successful read/write in the pinned revision. These structures are not interchangeable. `NDS_Shared` can autosave settings on leaving a native menu; temporary libmacro display overrides must not accidentally become persisted native settings.

Sources: [S8DS FileHandling.c](https://github.com/sknauth/S8DS/blob/2a986f7/source/FileHandling.c#L23-L140), [NitroGrafx FileHandling.c](https://github.com/sknauth/NitroGrafx/blob/38efdbb/source/FileHandling.c#L20-L120), [NDS_Shared FileHelper.c](https://github.com/FluBBaOfWard/NDS_Shared/blob/e598397/FileHelper.c#L176-L193), [EmuMenu.c](https://github.com/FluBBaOfWard/NDS_Shared/blob/e598397/EmuMenu.c#L264-L288).

### NesDS — INI with configurable shortcuts

`bootext()` searches for `nesDS.ini` in `/`, `/_dstwoplug/`, `/ismartplug/`, `/moonshl2/extlink/`, `/_iMenu/_ini/`, `/_plugin_/`, `/_nds/`, and finally the directory derived from `argv[0]`. The first existing path wins. If none exists, the path for a later save is `/nesDS.ini`. The `[nesDSrev2]` section includes render settings, `ScreenSwap`, `AllPixelOn`, autofire, SRAM policy, `StartIn`, shortcuts (`sc_*`) and gestures (`ge_*`). Shortcut masks can be numbers or symbolic strings. `bootext()` clears the shortcut table before reading the file: compiled table initializers and the distributed example INI must not be conflated with effective runtime defaults. Some settings are only applied for nonzero parsed values. `menu_saveini()` updates known keys using minIni; no libmacro settings should be inserted into this file. Exact handling of malformed values and preservation of comments/unknown keys by the bundled minIni implementation remain untested.

Sources: [romloader.c](https://github.com/sknauth/NesDS/blob/73b881b/arm9/source/romloader.c#L445-L537), [menu_func.c](https://github.com/sknauth/NesDS/blob/73b881b/arm9/source/menu_func.c#L1194-L1243), [release/nesDS.ini](https://github.com/sknauth/NesDS/blob/73b881b/release/nesDS.ini).

## 3. TWiLight Menu++ Macro Mode — version-specific verification

The inventory records TWiLight Menu++ v27.25.1. The source at that exact release tag confirms:

- `TWLSettings` initializes `macroMode` to false (`twlmenusettings.cpp`, line 43).
- The default INI path is `DSIMENUPP_INI`, defined as `sd:/_nds/TWiLightMenu/settings.ini`.
- When TWiLight itself is not running from SD, `loadSettings()` chooses `DSIMENUPP_INI_FC`, defined as `fat:/_nds/TWiLightMenu/settings.ini` (lines 158–164).
- `macroMode = settingsini.GetInt("SRLOADER", "MACRO_MODE", macroMode);` (line 222).
- The writer stores the same key with `SetInt` (line 427).

The observed contract for normal values is:

```ini
[SRLOADER]
MACRO_MODE=1
```

`0` means disabled; `1` means enabled. A missing key falls back to the initialized value on a fresh instance. libmacro should read the appropriate device/path only after filesystem initialization, never write this file, and treat invalid or inaccessible values as unknown. Do not blindly choose an INI from a different device when both exist. The launcher source establishes its own path-selection logic, not the active device or mount names available to every homebrew process. Verify these on the DSi and under both SDK families. Directly launched homebrew may still inherit the preference if the file is accessible; its presence does not prove that the application was launched by TWiLight. AP11 will examine launcher behavior separately.

Sources: [v27.25.1 release](https://github.com/DS-Homebrew/TWiLightMenu/releases/tag/v27.25.1), [bootstrappaths.h](https://github.com/DS-Homebrew/TWiLightMenu/blob/v27.25.1/universal/include/common/bootstrappaths.h#L15-L16), [twlmenusettings.h](https://github.com/DS-Homebrew/TWiLightMenu/blob/v27.25.1/universal/include/common/twlmenusettings.h#L20), [twlmenusettings.cpp](https://github.com/DS-Homebrew/TWiLightMenu/blob/v27.25.1/universal/source/common/twlmenusettings.cpp#L158-L222), [save path](https://github.com/DS-Homebrew/TWiLightMenu/blob/v27.25.1/universal/source/common/twlmenusettings.cpp#L386-L427).

## 4. Proposed libmacro configuration model

Use a separate small text configuration, provisionally INI. A candidate location is `<resolved device>:/_nds/libmacro/settings.ini` (not a selected path). Macro Mode and normal quit confirmation are device-wide preferences shared by all integrated emulators. The project owner explicitly rejected per-emulator overrides and per-emulator configuration UI for these two preferences during AP12 review. Use one optional global file, read by libmacro at startup; manual editing is sufficient. Native emulator settings remain independent. Native per-game settings remain untouched. No parser dependency has been selected; evaluate a bounded parser that builds with devkitARM and BlocksDS. Example only:

```ini
[meta]
format_version=1

[global]
macro_mode=inherit
confirm_quit=on
```

For macro mode, resolve an explicit global override (`on` or `off`), then a valid read-only launcher preference, then a built-in fallback (`off` proposed for normal dual-screen compatibility). `inherit` is absence of an override, not false. Quit confirmation resolves the global `confirm_quit` value (`on` or `off`), then the proposed built-in default `on`. TWiLight is not a source of quit-confirmation policy. Other frontend settings do not implicitly come from TWiLight. Hotkeys remain undecided; do not assign a default chord in AP09. Read both global preferences at startup; no emulator-specific setting or runtime configuration UI is required. Distinguish the requested preference from its effective value. A temporary display override must not rewrite a native `ScreenSwap` / `MAIN_ON_BOTTOM` preference. A dedicated Macro device may need an explicit `on` setting if no launcher config is accessible. Record the source of the effective value for diagnostics.

| Global value | TWiLight value | Effective macro mode |
| --- | --- | --- |
| on | any | on |
| off | any | off |
| inherit or missing | 1 | on |
| inherit or missing | 0 | off |
| inherit or missing | missing/invalid | off (proposed fallback) |

### Loading and saving

Load native configuration through the original code, then resolve libmacro policy and apply temporary effects through the adapter before exposing the gameplay UI where feasible. Preserve native state and dirty flags; do not invoke native save routines to persist libmacro policy. Startup hooks and ordering need emulator-specific verification. Use explicit device-rooted paths where supported, or a verified active-filesystem equivalent, without changing the emulator's working directory. A missing libmacro file should not trigger a write merely to record inherited defaults. Validate booleans/enums, bounds, strings and format versions. Unknown keys should not affect runtime and should be preserved on an explicit update where supported; refuse unsafe rewrites of newer schemas. Prefer staged write, checked close and replacement with backup/recovery as appropriate; FAT rename is not assumed power-failure atomic. Avoid filesystem I/O in interrupt or timing-critical code. No new dependency or on-disk format is committed by this analysis.

## 5. Proposed requirements

| ID | Requirement |
| --- | --- |
| CONFIG-001 | Keep native configuration and compatibility databases authoritative for emulator-specific settings. |
| CONFIG-002 | Store libmacro-owned settings separately; Macro Mode and quit confirmation are device-wide and require no per-emulator overrides or configuration UI. |
| CONFIG-003 | Resolve overrides deterministically and distinguish inherit from explicit off. |
| CONFIG-004 | Read the TWiLight macro preference without modifying launcher files. |
| CONFIG-005 | Version the libmacro schema. |
| CONFIG-006 | Validate inputs; tolerate missing or malformed configuration without crashing. |
| CONFIG-007 | Preserve native settings, working directory and dirty-state semantics during temporary frontend overrides. |
| CONFIG-008 | Make persistence explicit and avoid writes from IRQs or timing-critical paths. |
| CONFIG-009 | Handle SD/FAT write failures and recovery without silent data loss. |
| CONFIG-010 | Verify path resolution and parser behavior across both toolchains and on real hardware. |

## 6. Validation plan and open questions

- Compare pristine and modified emulator startup with existing native settings, including game-specific compatibility records and control profiles. Hash or back up test configuration files before and after read-only operations.
- Exercise the resolution table, missing/malformed INIs, unknown versions and keys, explicit off, duplicate keys (policy to be decided), and separate SD/flashcard files. Check that the current working directory is unchanged.
- Verify the launcher value against the actual DSi SD card and native launches; test without TWiLight, as well as dual-screen hardware. Verify filesystem mount names after native initialization in both SDK families.
- If library-owned settings writes are introduced later, test explicit saves, read-only media, full media, interrupted writes using disposable copies, and recovery. Manual configuration-file editing is sufficient initially. Confirm temporary overrides do not leak into native autosaves.
- Decide path, file layout, parser, schema and default/fallback policy before implementation. Do not import minIni or another parser before licensing and toolchain review.
- No hardware measurements or integration code yet. Multi-device conflict policy beyond the proposed active-device rule remains open. Test identical effective Macro Mode and quit-confirmation preferences across integrated emulators on the same device.

Next: AP10 — Persistent data and save-state management.
