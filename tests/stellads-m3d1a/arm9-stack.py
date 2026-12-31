#!/usr/bin/env python3
"""Check reviewed StellaDS ARM9 stack paths in the linked, pinned build.

Pass arm-none-eabi-objdump -Cd and arm-none-eabi-nm -nC output. Re-audit
the call paths when changing the toolchain. The storage paths below use
the SDK's DSi internal-SD driver and include its FIFO message buffer.
"""

import argparse
import re
from pathlib import Path


FOREGROUND = (
    "main", "dsMainLoop()", "macro_frontend::HandleGameplayInput(unsigned short&)",
    "macro_frontend::(anonymous namespace)::RunQuickMenu()",
)
DIRECTORY_SCAN = ("_FAT_directory_entryFromPath", "_FAT_directory_getNextEntry")
PARTIAL_READ = ("_FAT_cache_readPartialSector", "_FAT_cache_getPage")
FAT_NEXT = ("_FAT_fat_nextCluster", "_FAT_cache_readLittleEndianValue", "_FAT_cache_getPage")
FAT_UPDATE = ("_FAT_fat_linkFreeCluster", "_FAT_fat_writeFatEntry.part.0.isra.0",
              "_FAT_cache_writeLittleEndianValue", "_FAT_cache_getPage")
SD_READ = ("sdio_ReadSectors", "fifoSendDatamsg", "fifoInternalSend.part.0", "fifo_waitBlock")
SD_WRITE = ("sdio_WriteSectors", *SD_READ[1:])
STAT = ("stat", "_FAT_stat_r", *DIRECTORY_SCAN)
ADD_ENTRY = ("_FAT_directory_addEntry", "_FAT_directory_entryExists", "_FAT_directory_getNextEntry")
OPEN = ("fopen", "_fopen_r", "_open_r", "_FAT_open_r")
FLUSH = ("__sflush_r",)
WRITE = ("__swrite", "_write_r", "_FAT_write_r", "_FAT_file_extend_r",
         "_FAT_check_position_for_next_cluster.part.0", *FAT_UPDATE)


def frame_bytes(body, symbol):
    prologue = re.split(r"\sblx?\s", body, maxsplit=1)[0]
    pushed = sum(len(registers.split(",")) * 4
                 for registers in re.findall(r"\bpush\s+\{([^}]+)\}", prologue))
    local = sum(int(size) for size in re.findall(r"\bsub\s+sp,\s*(?:sp,\s*)?#(\d+)", prologue))
    if symbol in {"_FAT_directory_getNextEntry", "_FAT_directory_addEntry", "_FAT_rename_r", "_FAT_unlink_r"}:
        # Thumb loads the negative frame size from a literal pool and adds it to SP.
        literal = re.search(rf"ldr\s+r4,.*\(([0-9a-f]+) <{re.escape(symbol)}\+", prologue)
        assert literal and re.search(r"add\s+sp, r4", prologue), symbol
        value = re.search(rf"^\s*{literal[1]}:.*\.word\s+0x([0-9a-f]+)", body, re.M)
        assert value, symbol
        local += (1 << 32) - int(value[1], 16)
    if symbol == "fifoSendDatamsg":
        # The internal-SD callers (checked below) send 24 bytes, rounded to 8 bytes.
        assert re.search(r"mov\s+sp, r3", prologue)
        local += 24
    return pushed + local


def references(body, target):
    return re.search(rf"\b(?:blx?|b(?:\.n)?)\s+[0-9a-f]+ <{re.escape(target)}>", body)


def check_settings(bodies, symbols, dtcm_budget):
    def symbol_containing(text):
        match, = (symbol for symbol in bodies if text in symbol)
        return match

    def size(path):
        return sum(frame_bytes(bodies[symbol], symbol) for symbol in path)

    selector = symbol_containing("::SelectQuickMenuAction(")
    quick = symbol_containing("libmacro::RunQuickMenu(")
    page = symbol_containing("::RunGlobalSettings(")
    read_global = symbol_containing("libmacro::ReadGlobalSettings(")
    scan = symbol_containing("::Scan(__sFILE*")
    save = symbol_containing("libmacro::SaveGlobalSettings(")
    wrapper = "macro_frontend::(anonymous namespace)::SaveSettings(libmacro::GlobalSettings)"
    callback = symbol_containing("::_FUN(libmacro::GlobalSettings const*)")
    bridge = "StellaCallSettingsSave"
    for caller, callee in ((selector, quick), (quick, page), (page, read_global),
                           (read_global, scan), (wrapper, bridge), (callback, save),
                           (save, scan), (save, "rename"), (save, "unlink"), (save, "mkdir")):
        assert references(bodies[caller], callee), (caller, callee)
    assert re.search(r"blx\s+r\d+", bodies[page])  # MenuUi save callback.
    assert re.search(r"mov\s+sp, r0\n.*mov\s+r0, r1\n.*blx\s+r2\n.*mov\s+sp, r4", bodies[bridge])
    stack_base = int(re.search(r"^([0-9a-f]+) b .*::settingsSaveStack$", symbols, re.M)[1], 16)
    stack_size = 4096
    assert stack_base % 8 == 0 and 0x02000000 <= stack_base < 0x02400000
    assert f".word\t0x{stack_base + stack_size:08x}" in bodies[wrapper]
    # The SDK dispatches IRQ callbacks in System mode on the active stack.
    # Reserve 1 KiB on the settings stack in addition to the reviewed FAT chains.
    assert re.search(r"orr\s+r3, r3, #31\n.*msr\s+CPSR_fc, r3", bodies["got_handler"])
    irq_reserve = 1024

    read = ("fgets", "_fgets_r", "__srefill_r", "__sread", "_read_r", "_FAT_read_r",
            *FAT_NEXT, *SD_READ)
    flush = ("fclose", "_fclose_r", *FLUSH, *WRITE, *SD_WRITE)
    copy = ("fputs", "_fputs_r", "__sfvwrite_r", "_fflush_r", *FLUSH, *WRITE, *SD_WRITE)
    page_prefix = (*FOREGROUND, selector, quick, page)
    dtcm_paths = {
        "Settings, read/open": (*page_prefix, read_global, *OPEN, *DIRECTORY_SCAN, *FAT_NEXT, *SD_WRITE),
        "Settings, read/scan": (*page_prefix, read_global, scan, *read),
        "Settings, switch stack": (*page_prefix, wrapper, bridge),
    }
    alt_prefix = (callback, save)
    alt_paths = {
        "Settings, create directory": (*alt_prefix, "_FAT_mkdir_r", *ADD_ENTRY, *FAT_NEXT, *SD_WRITE),
        "Settings, create staging file": (*alt_prefix, *OPEN, *ADD_ENTRY, *FAT_NEXT, *SD_WRITE),
        "Settings, read existing file": (*alt_prefix, scan, *read),
        "Settings, copy to staging": (*alt_prefix, scan, *copy),
        "Settings, close staging": (*alt_prefix, *flush),
        "Settings, rename/create new entry": (*alt_prefix, "rename", "_rename_r", "_FAT_rename_r",
                                               *ADD_ENTRY, *FAT_NEXT, *SD_WRITE),
        "Settings, rename/remove old entry": (*alt_prefix, "rename", "_rename_r", "_FAT_rename_r",
                                               "_FAT_directory_removeEntry", "_FAT_directory_incrementDirEntryPosition",
                                               *FAT_NEXT, *SD_WRITE),
        "Settings, remove temporary or backup": (*alt_prefix, "unlink", "_unlink_r", "_FAT_unlink_r",
                                                   *DIRECTORY_SCAN, *FAT_NEXT, *SD_WRITE),
    }
    # The current writer calls a separate value formatter for known keys.
    # Account for that frame when it is present in the linked candidate.
    formatters = [symbol for symbol in bodies if "::WriteValues(__sFILE*" in symbol]
    if formatters:
        formatter, = formatters
        assert references(bodies[scan], formatter) and references(bodies[save], formatter)
        assert references(bodies[formatter], "fputs")
        alt_paths["Settings, copy known values"] = (*alt_prefix, scan, formatter, *copy)
        if references(bodies[formatter], "fputc"):
            alt_paths["Settings, write value terminator"] = (
                *alt_prefix, scan, formatter, "fputc", "_putc_r", "__swbuf_r", "_fflush_r", *FLUSH, *WRITE, *SD_WRITE)
    margins = []
    for label, budget, paths in (("Settings on DTCM stack", dtcm_budget, dtcm_paths),
                                 ("Settings on main-RAM save stack", stack_size - irq_reserve, alt_paths)):
        print(f"{label}: {budget} bytes available for reviewed paths")
        for name, path in paths.items():
            used = size(path)
            margins.append(budget - used)
            print(f"{name}: {used} bytes, headroom {margins[-1]:+d} bytes")
    return margins


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disassembly", type=Path)
    parser.add_argument("symbols", type=Path)
    parser.add_argument("--original", action="store_true", help="measure the overflowing first M3d.1c binary")
    args = parser.parse_args()
    bodies = dict(re.findall(r"^\w+ <(.+)>:\n([\s\S]*?)(?=\n\n|\Z)",
                             args.disassembly.read_text(), re.M))
    symbols = args.symbols.read_text()
    addresses = {name: int(re.search(rf"^([0-9a-f]+) \w {name}$", symbols, re.M)[1], 16)
                 for name in ("__sp_usr", "__dtcm_end")}
    budget = addresses["__sp_usr"] - addresses["__dtcm_end"]

    # VFS restores the newlib _stat_r/mkdir dispatcher frames before invoking libfat.
    dispatch_tail = r"pop\s+\{r4, r5, r6, lr\}.*\n.*bx\s+r3"
    assert re.search(dispatch_tail, bodies["_stat_r"])
    for driver in (SD_READ[0], SD_WRITE[0]):
        assert re.search(r"movs\s+r1, #24", bodies[driver])
        assert references(bodies[driver], "fifoSendDatamsg")

    def usage(path):
        return sum(frame_bytes(bodies[symbol], symbol) for symbol in (*FOREGROUND, *path))

    availability = ("SaveStateAvailable(bool)", *STAT)
    if args.original:
        paths = {"Original availability, SD cache miss": (*availability, *PARTIAL_READ, *SD_READ)}
    else:
        selector, = (symbol for symbol in bodies if "::SelectQuickMenuAction(" in symbol)
        directory_status, = (symbol for symbol in bodies if "::GetSaveDirectoryStatus()" in symbol)
        outer = bodies[FOREGROUND[-1]]
        snapshot_functions = ("SaveStateAvailable(bool)", "SaveState()", "LoadState()")
        for symbol in (selector, *snapshot_functions):
            assert references(outer, symbol), symbol
        assert not any(references(bodies[selector], symbol) for symbol in snapshot_functions)
        assert re.search(dispatch_tail, bodies["mkdir"])
        assert references(bodies["EnsureSaveStateDirectory()"], directory_status)
        assert references(bodies[directory_status], "stat")
        assert references(bodies["EnsureSaveStateDirectory()"], "mkdir")
        save = "SaveState()"
        save_clone = "SaveState() [clone .part.0]"
        assert references(bodies[save], "EnsureSaveStateDirectory()")
        if save_clone in bodies:
            assert references(bodies[save], save_clone)
            assert re.search(r"pop\s+\{r4, lr\}.*\n.*\bb\s+.*<SaveState\(\) \[clone .part.0\]>", bodies[save])
        save_io = (save_clone if save_clone in bodies else save,)
        assert references(bodies[save_io[0]], "fopen")
        ensure_dir = (save, "EnsureSaveStateDirectory()")
        # These alternatives account for directory scan at a FAT cluster boundary,
        # dirty cache eviction, stdio callbacks, cluster extension and close-time
        # flush/sync. Indirect callbacks are matched to this executable's SD VFS.
        paths = {
            "Availability, directory scan": (*availability, *PARTIAL_READ, *SD_READ),
            "Availability, FAT cluster boundary": (*availability, *FAT_NEXT, *SD_WRITE),
            "Save, directory check": (*ensure_dir, directory_status, *STAT, *FAT_NEXT, *SD_WRITE),
            "Save, create directory": (*ensure_dir, "_FAT_mkdir_r", *ADD_ENTRY, *FAT_NEXT, *SD_WRITE),
            "Save, open/create file": (*save_io, *OPEN, *ADD_ENTRY, *FAT_NEXT, *SD_WRITE),
            "Save, write and extend": (*save_io, "fwrite", "_fwrite_r", "__sfvwrite_r",
                                       "_fflush_r", *FLUSH, *WRITE, *SD_WRITE),
            "Save, flush on close": (*save_io, "fclose", "_fclose_r", *FLUSH, *WRITE, *SD_WRITE),
            "Save, sync on close": (*save_io, "fclose", "_fclose_r", "__sclose", "_close_r",
                                    "_FAT_close_r", "_FAT_syncToDisc.part.0",
                                    *PARTIAL_READ, *SD_WRITE),
            "Load, open file": ("LoadState()", *OPEN, *DIRECTORY_SCAN, *FAT_NEXT, *SD_WRITE),
            "Load, read": ("LoadState()", "fread", "_fread_r", "__srefill_r", "__sread",
                           "_read_r", "_FAT_read_r", *FAT_NEXT, *SD_READ),
        }
        result_dialog = "macro_frontend::(anonymous namespace)::ShowDialog(char const*, char const*, bool)"
        if result_dialog in bodies:
            dialog = "libmacro::RunDialog(libmacro::MenuUi const&, char const*, char const*, bool, char const*)"
            present = "macro_frontend::(anonymous namespace)::Present(unsigned char const*)"
            assert references(outer, result_dialog) and references(bodies[result_dialog], dialog)
            assert not any(references(bodies[result_dialog], symbol) for symbol in snapshot_functions)
            paths["Snapshot acknowledgement, presentation"] = (result_dialog, dialog, present, "swiWaitForVBlank")
        print(f"Quick Menu foreground frame: {frame_bytes(outer, FOREGROUND[-1])} bytes")
        print(f"Separate overlay frame: {frame_bytes(bodies[selector], selector)} bytes")

    print(f"Available foreground stack: {budget} bytes")
    margins = []
    for label, path in paths.items():
        total = usage(path)
        margins.append(budget - total)
        print(f"{label}: {total} bytes, headroom {margins[-1]:+d} bytes")
    if "StellaCallSettingsSave" in bodies:
        margins.extend(check_settings(bodies, symbols, budget))
    print(f"Minimum reviewed headroom: {min(margins):+d} bytes")
    return int(min(margins) <= 0)


if __name__ == "__main__":
    raise SystemExit(main())
