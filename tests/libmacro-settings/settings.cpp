#include <libmacro/hotkeys.h>
#include <libmacro/menu.h>
#include <libmacro/settings.h>

#include <cassert>
#include <cerrno>
#include <cstdio>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>
#include <sys/iosupport.h>
#include <sys/stat.h>

using namespace libmacro;
namespace fs = std::filesystem;

extern "C" FILE *__real_fopen(const char *, const char *);
extern "C" int __real_fclose(FILE *);
extern "C" int __real_mkdir(const char *, mode_t);
extern "C" int __real_rename(const char *, const char *);
extern "C" int __real_unlink(const char *);

namespace {
constexpr char Ini[] = "/_nds/libmacro/settings.ini";
constexpr char Backup[] = "/_nds/libmacro/settings.bak";
constexpr char Stage[] = "/_nds/libmacro/settings.tmp";
constexpr char Twilight[] = "/_nds/TWiLightMenu/settings.ini";
constexpr char SharedOff[] = "[meta]\nformat_version=1\n[global]\nmacro_mode=off\nconfirm_quit=off\n";
constexpr char LauncherOn[] = "[SRLOADER]\nMACRO_MODE=1\n";
const fs::path volume = fs::current_path();
FILE *stagingStream;
bool failClose, failInstall, failRestore;
unsigned writes, volumeLookups;
devoptab_t activeDevice{"sd"};

std::string_view OnStartupVolume(std::string_view path)
{
    assert(path.rfind("sd:/", 0) == 0);
    return path.substr(3);
}

fs::path Local(std::string_view path)
{
    assert(path.rfind("/_nds", 0) == 0);
    return volume / path.substr(1);
}

void Put(const char *path, std::string_view text)
{
    const auto local = Local(path);
    fs::create_directories(local.parent_path());
    std::ofstream file(local, std::ios::binary);
    file.write(text.data(), text.size());
    file.close();
    assert(file);
}

std::string Contents(const char *path)
{
    std::ifstream file(Local(path), std::ios::binary);
    assert(file);
    return {std::istreambuf_iterator<char>(file), {}};
}

void CheckPreferences(bool macro, bool quit)
{
    const auto prefs = LoadPreferences();
    assert(prefs.macroMode == macro && prefs.confirmQuit == quit);
}

std::deque<std::uint32_t> events;
std::uint32_t held;
unsigned presentations;
std::uint32_t Held() { return held; }
void Wait()
{
    assert(!events.empty());
    held = events.front();
    events.pop_front();
}
void Present(const std::uint8_t *) { ++presentations; }
const MenuUi ui{Held, Wait, Present};

// Open Options; the settings row is selected. Each input pair includes the release.
void RunSettingsMenu(std::initializer_list<std::uint32_t> presses)
{
    events = {0, key::X, key::X | key::A, 0};
    for (const auto press : presses) events.insert(events.end(), {press, 0});
    events.insert(events.end(), {key::B, 0}); // Back from the primary menu.
    held = key::QuickMenu | key::A;
    const auto settings = ActionBit(Action::GlobalSettings);
    assert(RunQuickMenu(ui, {settings, settings}, Action::Resume) == Action::Resume);
    assert(events.empty() && held == 0);
}
}

const devoptab_t *GetDeviceOpTab(const char *path)
{
    assert(std::string_view(path) == Ini);
    ++volumeLookups;
    return &activeDevice;
}

extern "C" FILE *__wrap_fopen(const char *path, const char *mode)
{
    const auto relative = OnStartupVolume(path);
    assert(std::string_view(mode) == "r" || relative == Stage);
    auto *file = __real_fopen(Local(relative).c_str(), mode);
    if (*mode == 'w') {
        stagingStream = file;
        ++writes;
    }
    return file;
}

extern "C" int __wrap_fclose(FILE *file)
{
    const bool fail = file == stagingStream && failClose;
    if (file == stagingStream) stagingStream = nullptr;
    const int result = __real_fclose(file);
    if (fail) { errno = EIO; return EOF; }
    return result;
}

extern "C" int __wrap_mkdir(const char *path, mode_t mode)
{
    const auto relative = OnStartupVolume(path);
    assert(relative == "/_nds" || relative == "/_nds/libmacro");
    return __real_mkdir(Local(relative).c_str(), mode);
}

extern "C" int __wrap_rename(const char *from, const char *to)
{
    const auto source = OnStartupVolume(from);
    const auto destination = OnStartupVolume(to);
    assert(source != Twilight && destination != Twilight);
    if ((source == Stage && failInstall) || (source == Backup && failRestore)) {
        errno = EIO;
        return -1;
    }
    // Do not rely on POSIX rename-over-existing behavior in these tests.
    if (fs::exists(Local(destination))) { errno = EEXIST; return -1; }
    return __real_rename(Local(source).c_str(), Local(destination).c_str());
}

extern "C" int __wrap_unlink(const char *path)
{
    const auto relative = OnStartupVolume(path);
    assert(relative == Stage || relative == Backup);
    return __real_unlink(Local(relative).c_str());
}

int main()
{
    CheckPreferences(false, false);
    GlobalSettings values;
    assert(ReadGlobalSettings(values) == SettingsResult::Ok);
    assert(values.macroMode == MacroOverride::Inherit && !values.confirmQuit);
    assert(!fs::exists(Local("/_nds")));
    assert(SaveGlobalSettings({MacroOverride::On, true}) == SettingsResult::Ok);
    CheckPreferences(true, true);
    assert(fs::exists(Local(Ini)) && !fs::exists(Local(Stage)) && !fs::exists(Local(Backup)));
    std::puts("PASS defaults and first save on empty volume");

    Put(Twilight, LauncherOn);
    Put(Ini, "\xef\xbb\xbf; keep\r\n[meta]\r\nformat_version=1\r\n[global]\r\n"
             "macro_mode=off\r\nfuture_setting=keep\r\n[other]\nmacro_mode=untouched\n"
             "[global]\nmacro_mode=on\nconfirm_quit=on");
    const auto media = volume / "roms";
    fs::create_directory(media);
    fs::current_path(media);
    activeDevice.name = "fat";
    assert(SaveGlobalSettings({MacroOverride::Off, true}) == SettingsResult::Ok);
    assert(fs::current_path() == media);
    CheckPreferences(false, true);
    assert(Contents(Ini).find("\xef\xbb\xbf; keep\r\n") == 0);
    assert(Contents(Ini).find("future_setting=keep\r\n[other]\nmacro_mode=untouched\n") != std::string::npos);
    assert(SaveGlobalSettings({MacroOverride::Inherit, false}) == SettingsResult::Ok);
    CheckPreferences(true, false);
    assert(Contents(Twilight) == LauncherOn);
    assert(volumeLookups == 1);
    std::puts("PASS version-one round trip, unknown keys, pinned volume and read-only launcher");

    const std::string binary = std::string(SharedOff) + std::string("key=\0binary\n", 12);
    for (const auto &bad : {std::string("[meta]\nformat_version=2\n"),
                            std::string("[global]\nmacro_mode=off\n"),
                            std::string(SharedOff) + "future=" + std::string(515, 'x'), binary}) {
        Put(Ini, bad);
        assert(ReadGlobalSettings(values) == SettingsResult::Unsupported);
        assert(SaveGlobalSettings({MacroOverride::On, true}) == SettingsResult::Unsupported);
        assert(Contents(Ini) == bad && !fs::exists(Local(Stage)));
    }
    std::puts("PASS unsupported files remain untouched");

    Put(Ini, SharedOff);
    failClose = true;
    assert(SaveGlobalSettings({MacroOverride::On, true}) == SettingsResult::StorageError);
    assert(Contents(Ini) == SharedOff && !fs::exists(Local(Stage)));
    failClose = false;
    failInstall = true;
    assert(SaveGlobalSettings({MacroOverride::On, true}) == SettingsResult::StorageError);
    assert(Contents(Ini) == SharedOff && !fs::exists(Local(Stage)) && !fs::exists(Local(Backup)));
    failRestore = true;
    assert(SaveGlobalSettings({MacroOverride::On, true}) == SettingsResult::StorageError);
    assert(!fs::exists(Local(Ini)) && Contents(Backup) == SharedOff);
    CheckPreferences(false, false);
    failInstall = failRestore = false;
    Put(Stage, "stale stage is ignored");
    assert(SaveGlobalSettings({MacroOverride::On, true}) == SettingsResult::Ok);
    assert(!fs::exists(Local(Backup)) && !fs::exists(Local(Stage)));
    CheckPreferences(true, true);
    std::puts("PASS write failure, install rollback and interrupted replacement recovery");

    fs::remove_all(Local("/_nds/libmacro"));
    Put("/_nds/libmacro", "not a directory");
    assert(SaveGlobalSettings({MacroOverride::On, true}) == SettingsResult::StorageError);
    assert(Contents("/_nds/libmacro") == "not a directory");
    fs::remove(Local("/_nds/libmacro"));
    std::puts("PASS blocked settings directory");

    Put(Ini, SharedOff);
    writes = presentations = 0;
    RunSettingsMenu({key::A, key::Up, key::A, key::B, key::B}); // No change; Save is inactive.
    assert(writes == 0 && Contents(Ini) == SharedOff);
    RunSettingsMenu({key::A, key::A, key::B | key::A, key::B}); // Draft canceled, B wins.
    assert(writes == 0 && Contents(Ini) == SharedOff);
    failClose = true;
    RunSettingsMenu({key::A, key::A, key::A, key::Down, key::A, key::Down, key::A,
                     key::A, key::B, key::B}); // Error, acknowledge, cancel retained draft.
    assert(writes == 1 && Contents(Ini) == SharedOff);
    failClose = false;
    const auto running = LoadPreferences();
    RunSettingsMenu({key::A, key::A, key::A, key::Down, key::A, key::Down, key::A, key::A, key::B});
    assert(writes == 2 && presentations > 8);
    assert(!running.macroMode && !running.confirmQuit);
    CheckPreferences(true, true);
    assert(Contents(Twilight) == LauncherOn);
    std::puts("PASS menu release, unchanged save, cancel, storage error and explicit save");
}
