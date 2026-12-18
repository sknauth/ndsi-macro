# AP10 — Persistent data and save-state management

Status: preliminary static source analysis, pending review. References use the emulator revisions established in `baseline.md`. No builds, hardware tests, source imports, or repository changes were performed. Proposed adapter behavior is not an approved specification.

## 1. Scope and ownership

Separate native save states (execution snapshots), battery-backed SRAM/NVRAM/BRAM, EEPROM, RTC data and writable media images. Configuration is covered by AP09. A snapshot is not necessarily a complete backup of external media or persistent game data. Retain the native serializers, filenames, directory conventions and compatibility checks. A common frontend should expose capabilities and coordinate operations, rather than implement emulated device serialization.

## 2. Native persistence comparison

| Emulator | Save-state filename | Native regular slots | Other persistent data | Validation observed |
| --- | --- | ---: | --- | --- |
| GimliDS | `sav/<media>.gss` | 1 | Writable disk images | Header `GimliSnapshot`, version 4, component read results |
| StellaDS | `sav/<rom>.sav` | 1 | `/data/StellaDS.EE` (SaveKey) | Version `0x0004` |
| GameYob | `<basename>.ys0`–`.ys9` | 10 | `.sav` (SRAM and selected RTC data), `.yss` (suspend) | Version 5; reader accepts older versions subject to its own checks |
| S8DS | `<basename>.sta` in resolved emulator folder | 1 | Per-game `.sav` SRAM | Expected byte count on shared loader |
| NesDS | `<rom>.ss0`–`.ss9` | 10 | `.sav` SRAM; optional `saves/` directory | Fixed-size read before native loader |
| NitroGrafx | `<basename>.sta` in resolved emulator folder | 1 | `nitrografx.brm` shared BRAM | Expected byte count on shared loader |

Names are illustrative; native working-directory, extension replacement, basename and device-root rules apply. The slot count describes the reviewed UI and native path, not a limit inherent in the serialization format. A `.sav` extension alone does not distinguish SRAM from a snapshot. Nested cartridge, archive and CD-image naming cases require hardware validation.

### GimliDS — snapshots and writable disks

`MainMenu()` constructs the `.gss` path from the loaded cartridge filename (preferred) or drive 8 path, under `sav/`, then invokes `C64::SaveSnapshot()` or `C64::LoadSnapshot()`. No numbered slot selector exists in this path. The serializer writes a header, version, flags, VIC/SID/CIA/CPU/cartridge/REU state and, with TrueDrive, the drive path and 1541 state. CPU RAM and REU data use compression. The functions are documented as requiring paused emulation in VBlank. The adapter must preserve the safe call context rather than call these routines directly from a generic IRQ or hotkey handler.

The loader applies components sequentially, can change drive preferences, and calls `Reset()` after certain failures. A failed load is therefore not guaranteed to preserve the running session. The serializer returns a Boolean, but some writes and close results are not included in that status (including portions of the TrueDrive path). Existing files are opened directly for writing. The header/version checks are useful but do not prove complete integrity or correct game identity.

Disk-sector writes can modify the original image independently of snapshots. The D64 writer checks the writable setting and byte count, then calls `fflush()` and `fsync()`; the GCR drive path also writes sectors and flushes. Do not equate loading a snapshot with rolling back disk modifications or claim power-loss durability from these calls alone. Use disposable copies of disks during tests. A future adapter may expose media-specific actions through the native menu, without making them generic save-state operations.

[GimliDS M2b](../emulators/gimlids-m2b.md) checks image writes and handles pending EasyFlash and GMOD2 storage during normal quit. Native `.ezf`, `.eep`, disk-image and snapshot formats are retained. In the owner’s [D64 follow-up](../emulators/gimlids-m2b.md#d64-persistence-follow-up), Fast Drive reopened the image and loaded and ran the saved program after restart. True Drive returned `?FILE NOT FOUND` when loading the directory, leaving write persistence unverified. The M2b procedure covers remaining persistence and error checks on disposable media.

Sources: [mainmenu.cpp: snapshot actions](https://github.com/sknauth/GimliDS/blob/6673889/arm9/source/mainmenu.cpp#L236-L292), [C64.cpp: version](https://github.com/sknauth/GimliDS/blob/6673889/arm9/source/C64.cpp#L79), [CPU serialization](https://github.com/sknauth/GimliDS/blob/6673889/arm9/source/C64.cpp#L447-L510), [snapshot save/load](https://github.com/sknauth/GimliDS/blob/6673889/arm9/source/C64.cpp#L772-L914), [1541d64.cpp](https://github.com/sknauth/GimliDS/blob/6673889/arm9/source/1541d64.cpp#L1328-L1363), [1541gcr.cpp](https://github.com/sknauth/GimliDS/blob/6673889/arm9/source/1541gcr.cpp#L488-L506).

### StellaDS — binary state and SaveKey

`MakeSaveName()` generates a single `sav/<rom>.sav` path. `SaveState()` serializes native state, including CPU, RAM, TIA, RIOT, mapper information, audio and emulator runtime fields. It converts many direct page pointers into typed offsets to support relocation across builds; some raw pointer values remain. The reader checks `SAVE_VERSION` (`0x0004`). This is not a guarantee of compatibility across releases. `dsSaveStateHandler()` provides save, restore and exit choices rather than numbered slots.

The reviewed writer opens the final filename, then proceeds to write without an explicit open-result check at that point. Many write results are not checked and the API returns `void`. A successful UI message cannot be assumed to prove durable storage. The save state includes `emuState`, `bHaltEmulation` and audio/timing-related state; loading it must not overwrite libmacro's independent frontend pause ownership.

SaveKey emulates a 32 KiB EEPROM backed by `/data/StellaDS.EE`. The gameplay loop writes dirty EEPROM data. The existing touch-menu path disallows save/restore while the EEPROM is busy (`IsBusy()`) and temporarily disables timer 2 audio IRQ and mutes the sound channel. A common hotkey must not bypass these checks or the audio transition. EEPROM persistence and full snapshot coverage are distinct; exact contents and flush guarantees need separate validation.

Sources: [savestate.cpp: version and name](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/savestate.cpp#L49-L94), [save and offsets](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/savestate.cpp#L94-L187), [load](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/savestate.cpp#L395-L418), [native menu](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/savestate.cpp#L692-L750), [SaveKey.cpp](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/emucore/SaveKey.cpp#L29-L55), [StellaDS.cpp: EEPROM writes](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/StellaDS.cpp#L1864-L1876), [busy check and audio](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/StellaDS.cpp#L2047-L2064).

### GameYob — slots, suspend, SRAM and RTC

The ROM menu exposes state slots 0–9 with save/load/delete. The native `Gameboy` methods use `<basename>.ysN` for normal states and `<basename>.yss` for suspend (`-1`). `checkStateExists()` enables/disables load and delete entries. Suspend is distinct from a regular slot; the ROM initialization path can restore the suspend state automatically under its own conditions. Preserve this distinction rather than presenting it as slot 10. Some contexts such as linked games restrict state operations; the adapter must honor native availability logic.

The versioned serializer (`STATE_VERSION = 5`) includes CPU/register state, palettes, VRAM, WRAM, HRAM, external RAM, RTC state, mapper-specific data and optional SGB data. The reader rejects version 0 or a version greater than the current version and has explicit branches for earlier versions. It does not consistently check every read result. Save returns `void`, and the menu displays `State saved.` after calling it without a propagated success status. Direct writes to the final name and unchecked write counts are limitations for a shared success-reporting API.

Native `.sav` stores SRAM plus clock data for MBC3/HuC3. `saveGame()` flushes the FAT cache and clears dirty-sector flags; DS autosaving also uses tracked file sectors and direct sector writes. Do not independently write SRAM, manipulate its open file, or invalidate the native cache. Critically, a successful normal state load with autosave enabled invokes `saveGame()` and may replace the persistent SRAM/RTC with older snapshot contents. Loading a snapshot is potentially destructive to a newer in-game save. Preserve existing behavior but make the side effect visible in the common UI where applicable. Loading also refreshes graphics and sound.

Sources: [menu.cpp: slot actions](https://github.com/sknauth/GameYob/blob/45599fb/platform/common/menu.cpp#L180-L217), [menu definitions](https://github.com/sknauth/GameYob/blob/45599fb/platform/common/menu.cpp#L400-L419), [gbmanager.cpp: capabilities](https://github.com/sknauth/GameYob/blob/45599fb/platform/common/gbmanager.cpp#L210-L231), [gameboy.cpp: suspend restore](https://github.com/sknauth/GameYob/blob/45599fb/platform/common/gameboy.cpp#L155-L170), [SRAM/RTC and autosave](https://github.com/sknauth/GameYob/blob/45599fb/platform/common/gameboy.cpp#L809-L880), [state version and save/load](https://github.com/sknauth/GameYob/blob/45599fb/platform/common/gameboy.cpp#L899-L1038), [load side effects, existence/delete](https://github.com/sknauth/GameYob/blob/45599fb/platform/common/gameboy.cpp#L1097-L1150).

### S8DS and NitroGrafx — NDS_Shared persistence helpers

Both use the same pinned `NDS_Shared` revision (`e5983976433169aa4e442507d87db812679ac419`) and expose `getStateSize()`, `packState()` and `unpackState()`. The shared file helper resolves the emulator folder, replaces the current filename extension with `.sta`, allocates a native-size buffer, and invokes the emulator serializer. It returns an error Boolean (`true` means error). The loader checks that the requested byte count was read before calling `unpackState()`; this does not establish exact file length, game identity, or cross-version compatibility. The helper does not add a format version of its own. Core-specific compatibility validation remains unreviewed.

The writer opens/truncates the existing file before allocating the state buffer; an allocation failure can therefore destroy a previously valid state. A short write is detected, but a failed close is not reflected in the status. The native wrappers return `void`, so forwarding an accurate success result requires adapter work. Helpers also call UI drawing routines and change the working directory via `findFolder()`. They are not standalone persistence APIs.

S8DS dispatches serialization according to machine type (MSX, Sord M5 or SMS-family path). It saves 8 KiB SRAM in a per-game `.sav` file under the resolved `s8ds` folder. Automatic NVRAM saves are gated by the cartridge SRAM flag; the explicit force-save action is separate. Native default settings include automatic NVRAM load/save; auto-load state is also supported as an option. Preserve system-specific serializers and the distinction between state and NVRAM.

NitroGrafx uses its native PC Engine serializer. BRAM is stored in the emulator-wide `nitrografx.brm` file, not one BRAM file per game. Its dirty flag gates saves and is cleared after the write/close path without a verified complete write result. The state-load wrapper closes the menu after successful load and waits for A release; this must be coordinated with the outer pause and input manager. HuCard and CD-ROM auto-load state paths exist; CD media/position restoration and naming collision behavior require additional tests.

Sources: [NDS_Shared FileHelper.c: state I/O](https://github.com/FluBBaOfWard/NDS_Shared/blob/e598397/FileHelper.c#L102-L175), [folder resolution](https://github.com/FluBBaOfWard/NDS_Shared/blob/e598397/FileHelper.c#L176-L193), [S8DS FileHandling.c: SRAM/state](https://github.com/sknauth/S8DS/blob/2a986f7/source/FileHandling.c#L141-L217), [S8DS load](https://github.com/sknauth/S8DS/blob/2a986f7/source/FileHandling.c#L218-L260), [NitroGrafx FileHandling.c: BRAM/state](https://github.com/sknauth/NitroGrafx/blob/38efdbb/source/FileHandling.c#L124-L187), [CD loading](https://github.com/sknauth/NitroGrafx/blob/38efdbb/source/FileHandling.c#L323-L340), [NDS_Shared menu autosave](https://github.com/FluBBaOfWard/NDS_Shared/blob/e598397/EmuMenu.c#L237-L288).

### NesDS — numbered states and SRAM

`write_savestate(int)` and `read_savestate(int)` accept slot numbers 0–9. They construct `.ssN` names by changing the ROM filename extension. The serializer uses a buffer at `freemem_start`; loads check for the expected `SAVESTATESIZE` bytes before applying state. The file wrapper does not establish a version or game-identity check; native serializer internals have not been fully audited. Save and load both reset recorder state on the opened-file path. Do not assume that rewind history survives a save/load operation.

SRAM uses a separate 8 KiB `.sav` file. `enter_save_context()` optionally creates and switches to `saves/`, disabling that option on failure. `leave_save_context()` changes back. Save operations call `fflush()` and `fclose()`, but do not propagate a verified write result. The public wrappers return `void`. The existing ARM9 loop includes automatic SRAM saving based on dirty flags and a loop counter. Preserve native scheduling and avoid touching the shared scratch buffer while the CPU core or rewind recorder uses it. The adapter needs a safe pause boundary and a reliable status result before exposing generic state hotkeys.

Sources: [misc.c: save context and SRAM](https://github.com/sknauth/NesDS/blob/73b881b/arm9/source/misc.c#L130-L205), [save/load states](https://github.com/sknauth/NesDS/blob/73b881b/arm9/source/misc.c#L208-L274), [menu_func.c: slots](https://github.com/sknauth/NesDS/blob/73b881b/arm9/source/menu_func.c#L58-L98), [arm9main.c: autosave and loop](https://github.com/sknauth/NesDS/blob/73b881b/arm9/source/arm9main.c#L203-L226).

## 3. Adapter design considerations (proposal)

Expose capabilities before actions: loaded media, native slot range, slot existence if available, save/load availability, busy state, and possible persistent-data side effects. One-slot emulators should not display nine fictitious slots. A common status vocabulary should distinguish success, unavailable, busy, missing, incompatible, I/O failure and unknown outcome; names and types are not finalized. Do not treat a void native call or a menu message as proof of success. Keep native save paths unchanged in the first integration. Additional slots, timestamps, previews and metadata are optional later features requiring explicit design and compatibility review.

A proposed operation sequence is: request from frontend or hotkey; validate capabilities and media identity; confirm overwrite or destructive load as appropriate; acquire an operation-specific pause reason at a safe emulator boundary; quiesce audio and relevant device activity through the adapter; execute native save/load; check outcome; refresh native graphics/audio and filter held input; release only the operation's pause reason. Coordinate this with AP05–AP08. On partial-load failure, stay paused and report the native recovery state rather than assume that resuming is safe. When a loaded state contains runtime pause flags, reconcile them with frontend pause ownership. Never perform filesystem I/O in interrupt or timing-critical code.

### Write safety

Many reviewed writers truncate the target before serialization completes. Before extending them with common hotkeys, investigate an emulator-owned staged-write implementation: serialize or stream into a temporary sibling file, check allocation and write results, flush/close and validate as supported, preserve the old valid file until the new one is complete, then replace using a documented backup/recovery sequence. Do not assume POSIX rename semantics, `fsync()` support or power-failure atomicity on the target FAT implementation. Verify replacement behavior on both SDKs; if space or memory is insufficient, abort without overwriting the old state. Avoid copying large save-state buffers unnecessarily on DS/DSi. Keep changes incremental and independent of the frontend library where appropriate.

Do not apply snapshot replacement logic blindly to open SRAM files, direct sector writes, shared BRAM, EEPROM or writable disk images. Those need native dirty tracking, ordering and device-specific flush semantics. A future quit-to-launcher path should honor native persistence and failure handling (AP11).

## 4. Proposed requirements

| ID | Requirement |
| --- | --- |
| SAVE-001 | Keep native serializers and file formats authoritative. |
| SAVE-002 | Distinguish snapshots from persistent game data and media images. |
| SAVE-003 | Expose actual slot capabilities and availability through adapters. |
| SAVE-004 | Coordinate state operations with native pause, audio, input and safe execution boundaries. |
| SAVE-005 | Preserve native busy checks and media/device constraints. |
| SAVE-006 | Report reliable outcomes; never fabricate success when status is unavailable. |
| SAVE-007 | Preserve old valid snapshots on failed saves where feasible. |
| SAVE-008 | Respect native version checks and disclose destructive load side effects. |
| SAVE-009 | Preserve working directory, cache ownership, dirty tracking and native auto-save semantics. |
| SAVE-010 | Verify compatibility, storage failure handling and recovery on real hardware. |

## 5. Validation plan and open questions

- Establish baseline tests with copies of ROMs, disk images and existing save files. Compare native and adapter save/load results on the same ROM/build; check actual state restoration, not only file creation.
- Test all regular slots where available, suspend separately, empty slots, wrong media, truncated/oversized/corrupt states and incompatible versions. Test state loads from older releases only where native compatibility is claimed, and do not infer forward compatibility.
- Test overwrite confirmation, full/read-only media, allocation failure, short write, failed close and interrupted write/recovery using disposable SD-card data. Verify the old valid snapshot survives when staged writing is introduced.
- Test nested pause ownership and safe resume, muted audio, held buttons, active EEPROM transactions, disk writes, SRAM auto-save, CD playback and rewind recording. Verify GameYob's load-to-SRAM side effect, NitroGrafx shared BRAM and GimliDS disk-image changes explicitly.
- Determine exact native error propagation and safe boundaries, state-size limits, buffer lifetime and game-identity validation. Core serializers (notably NesDS, S8DS and NitroGrafx) still require targeted inspection before changes. Neither SD-card durability nor cross-version compatibility has been measured.
- Decide whether one-slot adapters should ever gain additional slots; no format migration, extra metadata or shared state-directory policy is approved. No source was copied and no changes were made to any repository.

Next: AP11 — Launcher integration.
