#include "MacroMode.h"

#include <cassert>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <string>

static const char *globalIni;
static const char *launcherIni;
static unsigned launcherReads;

extern "C" FILE *__wrap_fopen(const char *path, const char *mode)
{
    assert(std::strcmp(mode, "r") == 0);
    const char *contents;
    if (std::strcmp(path, "/_nds/libmacro/settings.ini") == 0)
        contents = globalIni;
    else if (std::strcmp(path, "/_nds/libmacro/settings.bak") == 0)
        contents = nullptr;
    else {
        assert(std::strcmp(path, "/_nds/TWiLightMenu/settings.ini") == 0);
        ++launcherReads;
        contents = launcherIni;
    }
    if (!contents) {
        errno = ENOENT;
        return nullptr;
    }

    FILE *file = std::tmpfile();
    assert(file);
    assert(std::fputs(contents, file) >= 0);
    std::rewind(file);
    return file;
}

int main()
{
    const char *on = "[SRLOADER]\nMACRO_MODE=1";
    const char *off = "[SRLOADER]\nMACRO_MODE=0\n";
    const std::string longLauncher = "[SRLOADER]\nOTHER=" + std::string(512, 'x') + "\nMACRO_MODE=1\n";
    const std::string longRepeat = "[SRLOADER]\nMACRO_MODE=1\nMACRO_MODE=0" + std::string(512, ' ') + "\n";
#ifdef GIMLIDS_M2B
    const std::string longQuit = "[meta]\nformat_version=1\n[global]\nconfirm_quit=on" + std::string(512, ' ') + "\n";
#endif
    const struct {
        const char *global;
        const char *launcher;
        bool macro;
        unsigned reads;
        bool quit = false;
    } cases[] = {
        {nullptr, nullptr, false, 1},
        {nullptr, on, true, 1},
        {nullptr, off, false, 1},
        {nullptr, "[SRLOADER]\nMACRO_MODE=2", false, 1},
        {nullptr, "[other]\nMACRO_MODE=1", false, 1},
        {nullptr, "[SRLOADER]\nMACRO_MODE=1\nMACRO_MODE=0", false, 1},
        {nullptr, longLauncher.c_str(), true, 1},
        {nullptr, longRepeat.c_str(), false, 1},
        {nullptr, "\xef\xbb\xbf[SRLOADER]\r\n MACRO_MODE = 1 ; comment\r\n", true, 1},
        {"[meta]\nformat_version=1\n[global]\nmacro_mode=on\n", off, true, 0},
        {"[meta]\nformat_version=1\n[global]\nmacro_mode=off\n", on, false, 0},
        {"[global]\nmacro_mode=inherit\n[meta]\nformat_version=1", on, true, 1},
        {"[meta]\nformat_version=2\n[global]\nmacro_mode=off\n", on, true, 1},
        {"[global]\nmacro_mode=on\n", off, false, 1},
        {"[meta]\nformat_version=1\nformat_version=1\n[global]\nmacro_mode=off\n", on, true, 1},
        {"[meta]\nformat_version=1\n[global]\nmacro_mode=off\nmacro_mode=off\n", on, true, 1},
        {"[meta]\nformat_version=1\n[global]\nmacro_mode=garbage\nconfirm_quit=off\n", on, true, 1},
#ifdef GIMLIDS_M2B
        {"[meta]\nformat_version=1\n[global]\nmacro_mode=off\nconfirm_quit=on\n", on, false, 0, true},
        {"[meta]\nformat_version=1\n[global]\nmacro_mode=on\nconfirm_quit=off\n", off, true, 0},
        {"[meta]\nformat_version=1\n[global]\nconfirm_quit=on\n", on, true, 1, true},
        {nullptr, "[SRLOADER]\nMACRO_MODE=1\nconfirm_quit=on\n", true, 1},
        {"[meta]\nformat_version=1\n[global]\nconfirm_quit=inherit\n", on, true, 1},
        {"[meta]\nformat_version=1\n[global]\nconfirm_quit=on\nconfirm_quit=on\n", off, false, 1},
        {"[meta]\nformat_version=2\n[global]\nconfirm_quit=on\n", off, false, 1},
        {"[meta]\nformat_version=1\n[other]\nconfirm_quit=on\n", off, false, 1},
        {longQuit.c_str(), off, false, 1},
        {"\xef\xbb\xbf[meta]\r\nformat_version=1\r\n[global]\r\n  confirm_quit = on ; comment\r\n", nullptr, false, 1, true},
#endif
    };

    std::size_t caseNumber = 0;
    for (const auto &test : cases) {
        ++caseNumber;
        globalIni = test.global;
        launcherIni = test.launcher;
        launcherReads = 0;
        LoadMacroMode();
        bool matches = macroMode == test.macro && launcherReads == test.reads;
#ifdef GIMLIDS_M2B
        if (confirmQuit != test.quit) {
            std::fprintf(stderr, "Configuration case %zu expected confirm_quit=%d, got %d.\n",
                         caseNumber, test.quit, confirmQuit);
            matches = false;
        }
#endif
        if (!matches) {
            std::fprintf(stderr,
                         "Configuration case %zu failed. Expected Macro Mode %d and %u launcher reads, got %d and %u.\n",
                         caseNumber, test.macro, test.reads, macroMode, launcherReads);
            return 1;
        }
    }
    std::printf("%zu configuration cases passed\n", caseNumber);
}
