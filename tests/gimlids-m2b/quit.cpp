#include "platform.h"
#include "MacroMode.h"
#include "Quit.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>
#include <deque>
#include <string>
#include <string_view>

bool macroMode = false;
bool confirmQuit = false;
int bg1b = 0;
u32 REG_POWERCNT = 0;
std::int8_t currentBrightness = -6;
u16 dimDampen = 12;

namespace {
constexpr u32 Chord = KEY_L | KEY_R | KEY_DOWN | KEY_B;
constexpr unsigned TwoSeconds = 101;
constexpr int OriginalBrightness = -6;
u32 physicalKeys = 0;
unsigned waits = 0;
int subBrightness = OriginalBrightness;
std::deque<u32> input;
std::array<u16, 32 * 24> tileMap;
std::string dialogue;
Cartridge cart;
Drive fastDrive;
Drive trueDrive;
C64 c64{&cart, &fastDrive, &trueDrive};

void Tick(unsigned frames)
{
    for (unsigned i = 0; i < frames; ++i) SampleQuitShortcut();
}

void CheckRestoredDisplay(u32 route)
{
    assert(REG_POWERCNT == route);
    assert(currentBrightness == OriginalBrightness && subBrightness == OriginalBrightness);
    assert(dimDampen == 12);
    assert(std::all_of(tileMap.begin(), tileMap.end(), [](u16 tile) { return tile == 42; }));
}
}

C64 *gTheC64 = &c64;

// Test the production debounce and retry policy with simulated media I/O.
#include "cart_pending.inc"

bool Cartridge::PersistFlash()
{
    ++attempts;
    return writable;
}

DiskQuitStatus Drive::FlushPendingWrites()
{
    assert(c64.IsPaused());
    ++checks;
    return status;
}

bool C64::IsPaused() const { return paused; }
void C64::Pause() { assert(!paused); paused = true; }
void C64::Resume() { assert(paused); paused = false; }

u32 keysCurrent() { return physicalKeys; }

void swiWaitForVBlank()
{
    assert(++waits < 100);
    physicalKeys = input.empty() ? 0 : input.front();
    if (!input.empty()) input.pop_front();
    SampleQuitShortcut();
}

u16 *bgGetMapPtr(int bg) { assert(bg == bg1b); return tileMap.data(); }
void setBrightness(int screen, int value) { assert(screen == 2); subBrightness = value; }
void lcdMainOnTop() { REG_POWERCNT |= POWER_SWAP_LCDS; }
void lcdMainOnBottom() { REG_POWERCNT &= ~POWER_SWAP_LCDS; }

void DSPrint(int x, int y, int, char *message)
{
    assert(c64.IsPaused());
    if (macroMode) assert(REG_POWERCNT & POWER_SWAP_LCDS);
    assert(subBrightness == 0);
    const std::string_view line(message);
    assert(line.size() == 32);
    std::copy(line.begin(), line.end(), tileMap.begin() + y * 32 + x);
    dialogue += line;
}

int main(int argc, char **argv)
{
    assert(argc == 2);
    const std::string_view scenario(argv[1]);
    tileMap.fill(42);

    if (scenario == "hold") {
        physicalKeys = KEY_L | KEY_R;
        assert(ReadMenuKeys() == physicalKeys);
        physicalKeys = Chord;
        for (int i = 0; i < 300; ++i) assert(ReadMenuKeys() == 0);
        assert(!QuitAccepted());
        Tick(TwoSeconds);
        assert(ReadMenuKeys() == 0 && !QuitAccepted());
        physicalKeys = Chord & ~KEY_B;
        Tick(1);
        assert(ReadMenuKeys() == 0);
        physicalKeys = Chord;
        Tick(TwoSeconds);
        physicalKeys |= KEY_LID;
        Tick(1);
        physicalKeys &= ~KEY_LID;
        Tick(TwoSeconds);
        assert(ReadMenuKeys() == 0 && !QuitAccepted());
        Tick(1);
        assert(ReadMenuKeys() == 0 && QuitAccepted());
        Tick(200);
        assert(ReadMenuKeys() == 0 && fastDrive.checks == 1 && trueDrive.checks == 1);
        assert(dialogue.empty());
    } else if (scenario == "macro-cancel") {
        macroMode = confirmQuit = true;
        physicalKeys = Chord;
        cart.dirtyFlash = 2;
        input = {Chord, Chord, 0, KEY_B, 0};
        Tick(TwoSeconds + 1);
        assert(ReadQuitFilteredKeys(physicalKeys) == 0);
        assert(!QuitAccepted() && !c64.IsPaused() && cart.attempts == 0 && fastDrive.checks == 0);
        assert(dialogue.find("QUIT GIMLIDS?") != std::string::npos);
        assert(ReadQuitFilteredKeys(KEY_B) == KEY_B);
        CheckRestoredDisplay(0);
    } else if (scenario == "dual-cancel-paused") {
        confirmQuit = true;
        c64.paused = true;
        REG_POWERCNT = POWER_SWAP_LCDS;
        physicalKeys = KEY_A;
        input = {KEY_A, 0, KEY_A | KEY_B, 0};
        RequestQuit(c64);
        assert(!QuitAccepted() && c64.IsPaused() && fastDrive.checks == 0);
        CheckRestoredDisplay(POWER_SWAP_LCDS);
    } else if (scenario == "menu-confirm") {
        confirmQuit = true;
        c64.paused = true;
        physicalKeys = KEY_A;
        input = {KEY_A, 0, KEY_A, 0};
        cart.dirtyFlash = 4;
        RequestQuit(c64);
        assert(QuitAccepted() && c64.IsPaused());
        assert(cart.attempts == 1 && cart.dirtyFlash == 0);
        assert(fastDrive.checks == 1 && trueDrive.checks == 1);
    } else if (scenario == "cartridge-retry") {
        cart.dirtyFlash = 1;
        cart.writable = false;
        cart.CartFrame();
        assert(cart.dirtyFlash == 0 && cart.attempts == 1);
        input = {0, KEY_B, 0};
        RequestQuit(c64);
        assert(!QuitAccepted() && !c64.IsPaused() && cart.attempts == 2 && fastDrive.checks == 0);
        assert(dialogue.find("CARTRIDGE SAVE FAILED") != std::string::npos);
        cart.writable = true;
        RequestQuit(c64);
        assert(QuitAccepted() && cart.attempts == 3 && trueDrive.checks == 1);
    } else if (scenario == "disk-errors") {
        for (const auto status : {DiskQuitStatus::Busy, DiskQuitStatus::WriteFailed}) {
            fastDrive.status = status;
            input = {0, KEY_A, 0};
            RequestQuit(c64);
            assert(!QuitAccepted() && !c64.IsPaused() && trueDrive.checks == 0);
        }
        assert(dialogue.find("CLOSE OPEN C64 DISK FILES") != std::string::npos);
        assert(dialogue.find("DISK IMAGE WRITE FAILED") != std::string::npos);
        fastDrive.status = DiskQuitStatus::Ready;
        for (const auto status : {DiskQuitStatus::Busy, DiskQuitStatus::WriteFailed}) {
            trueDrive.status = status;
            input = {0, KEY_B, 0};
            RequestQuit(c64);
            assert(!QuitAccepted() && !c64.IsPaused());
        }
        assert(dialogue.find("WAIT FOR TRUE DRIVE TO IDLE") != std::string::npos);
        assert(dialogue.find("TRUE DRIVE DISK WRITE FAILED") != std::string::npos);
        trueDrive.status = DiskQuitStatus::Ready;
        RequestQuit(c64);
        assert(QuitAccepted() && trueDrive.checks == 3);
    } else {
        return 2;
    }
    std::printf("PASS %s\n", argv[1]);
}
