// SPDX-FileCopyrightText: 2026 Steffen Knauth
// SPDX-License-Identifier: MIT

#include <libmacro/settings.h>

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#ifdef ARM9
#include <sys/iosupport.h>
#endif

namespace libmacro {
namespace {
enum Path { Root, Directory, Global, Backup, Staging, Launcher };
char paths[][64] = {"/_nds", "/_nds/libmacro", "/_nds/libmacro/settings.ini",
                    "/_nds/libmacro/settings.bak", "/_nds/libmacro/settings.tmp",
                    "/_nds/TWiLightMenu/settings.ini"};
#ifdef ARM9
bool volumePinned = false;

void PinStartupVolume()
{
    if (volumePinned) return;
    // An unqualified path selects the same devoptab as the original reader.
    const auto *device = GetDeviceOpTab(paths[Global]);
    if (!device || !device->name || !*device->name) return;
    const size_t length = strlen(device->name);
    if (length > 15) return;
    for (auto &path : paths) {
        memmove(path + length + 1, path, strlen(path) + 1);
        memcpy(path, device->name, length);
        path[length] = ':';
    }
    volumePinned = true;
}
#endif

struct SettingValue {
    MacroOverride value = MacroOverride::Inherit;
    bool seen = false;

    void Read(const char *text, bool truncated, bool global)
    {
        // A repeated key is ambiguous regardless of the order of its values.
        if (truncated || seen) value = MacroOverride::Inherit;
        else if (strcmp(text, global ? "on" : "1") == 0) value = MacroOverride::On;
        else if (strcmp(text, global ? "off" : "0") == 0) value = MacroOverride::Off;
        seen = true;
    }
};

struct ScanResult {
    GlobalSettings settings;
    bool valid;
    bool editable;
    bool ioOk;
};

char *Trim(char *text)
{
    while (isspace(static_cast<unsigned char>(*text))) ++text;
    char *end = text + strlen(text);
    while (end > text && isspace(static_cast<unsigned char>(end[-1]))) --end;
    *end = '\0';
    return text;
}

bool WriteValues(FILE *file, GlobalSettings settings)
{
    const char *macro = "macro_mode=inherit\n";
    if (settings.macroMode == MacroOverride::On) macro = "macro_mode=on\n";
    if (settings.macroMode == MacroOverride::Off) macro = "macro_mode=off\n";
    return fputs(macro, file) >= 0 &&
           fputs(settings.confirmQuit ? "confirm_quit=on\n" : "confirm_quit=off\n", file) >= 0;
}

// Foreground only. Keep the line buffers off the small DS ARM9 stack.
char line[512];
char parsedLine[sizeof(line)];

ScanResult Scan(FILE *file, bool global, FILE *copy = nullptr, GlobalSettings edits = {})
{
    const char *section = global ? "[global]" : "[SRLOADER]";
    const char *key = global ? "macro_mode" : "MACRO_MODE";
    bool inSettings = false;
    bool inMeta = false;
    bool versionSeen = false;
    bool validVersion = false;
    bool firstLine = true;
    bool editable = true;
    bool ioOk = true;
    bool valuesWritten = false;
    bool needsNewline = false;
    SettingValue macro;
    SettingValue quit;

    for (;;) {
        // Find the terminator written by fgets even if an input line contains NUL.
        memset(line, 0xff, sizeof(line));
        if (!fgets(line, sizeof(line), file)) break;
        size_t length = sizeof(line) - 1;
        while (line[length] != '\0') --length;
        const bool ended = length && line[length - 1] == '\n';
        const bool truncated = !ended && !feof(file);
        const bool binary = memchr(line, '\0', length) != nullptr;
        if (truncated) {
            int ch;
            do { ch = fgetc(file); } while (ch != '\n' && ch != EOF);
        }
        if (truncated || binary) editable = false;
        if (binary) {
            firstLine = false;
            continue;
        }

        memcpy(parsedLine, line, length + 1);
        char *text = parsedLine;
        if (firstLine && strncmp(text, "\xef\xbb\xbf", 3) == 0) text += 3;
        firstLine = false;
        text[strcspn(text, ";#")] = '\0';
        text = Trim(text);
        bool editedKey = false;
        bool startValues = false;
        if (*text == '[') {
            inSettings = !truncated && strcmp(text, section) == 0;
            inMeta = !truncated && global && strcmp(text, "[meta]") == 0;
            startValues = inSettings && !valuesWritten;
        } else if (char *equals = strchr(text, '=')) {
            *equals = '\0';
            const char *name = Trim(text);
            const char *value = Trim(equals + 1);
            if (inMeta && strcmp(name, "format_version") == 0) {
                validVersion = !truncated && !versionSeen && strcmp(value, "1") == 0;
                versionSeen = true;
            } else if (inSettings) {
                if (strcmp(name, key) == 0) {
                    macro.Read(value, truncated, global);
                    editedKey = true;
                }
                if (global && strcmp(name, "confirm_quit") == 0) {
                    quit.Read(value, truncated, true);
                    editedKey = true;
                }
            }
        }
        if (copy && ioOk && editable && !editedKey) {
            ioOk = fputs(line, copy) >= 0;
            needsNewline = !ended;
            if (ioOk && startValues) {
                ioOk = (!needsNewline || fputc('\n', copy) != EOF) && WriteValues(copy, edits);
                valuesWritten = true;
                needsNewline = false;
            }
        }
    }
    if (copy && ioOk && editable && validVersion && !valuesWritten)
        ioOk = (!needsNewline || fputc('\n', copy) != EOF) &&
               fputs("\n[global]\n", copy) >= 0 && WriteValues(copy, edits);
    return {{macro.value, quit.value == MacroOverride::On}, !global || validVersion,
            editable, ioOk && !ferror(file)};
}

FILE *OpenGlobal(bool &isPrimary)
{
    isPrimary = true;
    FILE *file = fopen(paths[Global], "r");
    if (!file && errno == ENOENT) {
        // Interrupted replacement: only recover when the primary is absent.
        isPrimary = false;
        file = fopen(paths[Backup], "r");
    }
    return file;
}

bool EnsureDirectory(Path path)
{
    return mkdir(paths[path], 0777) == 0 || errno == EEXIST;
}

bool RemoveIfPresent(Path path)
{
    return unlink(paths[path]) == 0 || errno == ENOENT;
}
}

SettingsResult ReadGlobalSettings(GlobalSettings &settings)
{
    settings = {};
    bool isPrimary;
    FILE *file = OpenGlobal(isPrimary);
    if (!file) return errno == ENOENT ? SettingsResult::Ok : SettingsResult::StorageError;
    const auto result = Scan(file, true);
    if (fclose(file) != 0 || !result.ioOk) return SettingsResult::StorageError;
    if (result.valid) settings = result.settings;
    return result.valid && result.editable ? SettingsResult::Ok : SettingsResult::Unsupported;
}

Preferences LoadPreferences()
{
#ifdef ARM9
    PinStartupVolume();
#endif
    GlobalSettings settings;
    ReadGlobalSettings(settings);
    if (settings.macroMode == MacroOverride::Inherit) {
        if (FILE *file = fopen(paths[Launcher], "r")) {
            const auto result = Scan(file, false);
            if (fclose(file) == 0 && result.ioOk) settings.macroMode = result.settings.macroMode;
        }
    }
    return {settings.macroMode == MacroOverride::On, settings.confirmQuit};
}

SettingsResult SaveGlobalSettings(GlobalSettings settings)
{
#ifdef ARM9
    if (!volumePinned) return SettingsResult::StorageError;
#endif
    bool primary;
    FILE *source = OpenGlobal(primary);
    if (!source && errno != ENOENT) return SettingsResult::StorageError;
    if (!EnsureDirectory(Root) || !EnsureDirectory(Directory) || !RemoveIfPresent(Staging)) {
        if (source) fclose(source);
        return SettingsResult::StorageError;
    }
    FILE *output = fopen(paths[Staging], "w");
    if (!output) {
        if (source) fclose(source);
        return SettingsResult::StorageError;
    }
    SettingsResult status = SettingsResult::Ok;
    if (source) {
        const auto result = Scan(source, true, output, settings);
        if (fclose(source) != 0 || !result.ioOk) status = SettingsResult::StorageError;
        else if (!result.valid || !result.editable) status = SettingsResult::Unsupported;
    } else if (fputs("[meta]\nformat_version=1\n\n[global]\n", output) < 0 || !WriteValues(output, settings)) {
        status = SettingsResult::StorageError;
    }
    if (fclose(output) != 0) status = SettingsResult::StorageError;
    if (status != SettingsResult::Ok) {
        unlink(paths[Staging]);
        return status;
    }

    // FAT replacement is not power-failure atomic. Keep the old contents
    // readable as a backup until the closed staging file has been installed.
    if (primary && (!RemoveIfPresent(Backup) || rename(paths[Global], paths[Backup]) != 0)) {
        unlink(paths[Staging]);
        return SettingsResult::StorageError;
    }
    if (rename(paths[Staging], paths[Global]) != 0) {
        if (primary) rename(paths[Backup], paths[Global]);
        unlink(paths[Staging]);
        return SettingsResult::StorageError;
    }
    unlink(paths[Backup]);
    return SettingsResult::Ok;
}
}
