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
#ifdef TEST_OPTIONS_PAGE
#include <libmacro/hotkeys.h>
#endif
#ifdef GIMLIDS_M3C
#include "NativeActions.h"
#include <cstring>
#include <sys/stat.h>
#endif

bool macroMode = false;
bool confirmQuit = false;
int bg1b = 0;
u32 REG_POWERCNT = 0;
std::int8_t currentBrightness = -6;
u16 dimDampen = 12;

#ifdef GIMLIDS_M3B
u32 REG_DISPCNT = 0x10c05, REG_DISPCNT_SUB = 0x10300;
u16 REG_MASTER_BRIGHT = 0x8002, REG_MASTER_BRIGHT_SUB = 0x8006;
u8 VRAM_D_CR = 0x80, VRAM_E_CR = 0x80;
u16 OAM[512], OAM_SUB[512];
u16 SPRITE_PALETTE[16], SPRITE_PALETTE_SUB[16];
u16 SPRITE_GFX[6144], SPRITE_GFX_SUB[6144];

void vramSetBankD(u8 mode) { VRAM_D_CR = 0x80 | mode; }
void vramSetBankE(u8 mode) { VRAM_E_CR = 0x80 | mode; }
#endif

#ifdef GIMLIDS_M3C
DrivePrefs TheDrivePrefs;
char CartFilename[256];
int bDelayLoadPRG = 0, bDelayLoadCRT = 0;
u8 bKeyboardShowing = 0;
#endif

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
#ifdef GIMLIDS_M3B
constexpr u32 QuickChord = KEY_L | KEY_R | KEY_SELECT;
unsigned shown = 0, dialogFrames = 0;
bool drewOnSub = false;

std::deque<u32> DialogInput(u32 held, u32 answer)
{
    return {held, held, 0, answer, 0, 0};
}
#endif
#ifdef GIMLIDS_M3C
bool mediaReady = false;
bool saveSuccess = true;
SnapshotLoadResult loadResult = SnapshotLoadResult::Loaded;
unsigned saves = 0, loads = 0, menuOpens = 0, keyboardRestores = 0;
std::string snapshotPath;
std::string resetCalls;
bool nativeSwap = false;

void SelectBySteps(unsigned steps, u32 direction = KEY_DOWN)
{
    input = {0, 0}; // Open overlay and draw the first frame.
    for (unsigned step = 0; step < steps; ++step) {
        input.push_back(direction);
        input.push_back(0);
    }
    input.insert(input.end(), {KEY_A, 0, 0});
}

void SelectEmulatorMenu()
{
#ifdef TEST_OPTIONS_PAGE
    input = {0, 0, libmacro::key::X, 0, KEY_UP, 0, KEY_A, 0, 0};
#else
    SelectBySteps(2, KEY_UP);
#endif
}

void AnswerDialog(u32 key)
{
    const auto answer = DialogInput(0, key);
    input.insert(input.end(), answer.begin(), answer.end());
}
#endif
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
#ifdef GIMLIDS_M3B
    assert(REG_DISPCNT == 0x10c05 && REG_DISPCNT_SUB == 0x10300);
    assert(REG_MASTER_BRIGHT == 0x8002 && REG_MASTER_BRIGHT_SUB == 0x8006);
    assert(VRAM_D_CR == 0x80 && VRAM_E_CR == 0x80);
    for (const auto *oam : {OAM, OAM_SUB})
        assert(std::all_of(oam, oam + 512, [](u16 word) { return word == 42; }));
    for (const auto *palette : {SPRITE_PALETTE, SPRITE_PALETTE_SUB})
        assert(std::all_of(palette, palette + 16, [](u16 word) { return word == 42; }));
    assert(shown > 0);
#endif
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

#ifdef GIMLIDS_M3C
bool C64::HasSnapshotMedia() const { return mediaReady; }
bool C64::SaveSnapshot(const char *path)
{
    assert(IsPaused());
    ++saves;
    snapshotPath = path;
    return saveSuccess;
}
SnapshotLoadResult C64::LoadSnapshot(const char *path)
{
    assert(IsPaused());
    ++loads;
    snapshotPath = path;
    return loadResult;
}
void C64::RemoveCart() { assert(IsPaused()); resetCalls += 'C'; }
void C64::PatchKernal(bool trueDrive)
{
    assert(IsPaused() && trueDrive == TheDrivePrefs.TrueDrive);
    resetCalls += 'K';
}
void C64::Reset() { assert(IsPaused()); resetCalls += 'R'; }

void check_and_make_sav_directory() { mkdir("sav", 0777); }
void ShowKeyboard() { ++keyboardRestores; bKeyboardShowing = 1; }
u8 MainMenu(C64 *machine)
{
    using libmacro::Action;
    using libmacro::ActionBit;
    assert(machine->IsPaused());
    if (macroMode) assert(REG_POWERCNT & POWER_SWAP_LCDS);
    const auto actions = frontend::QuickMenuActions(*machine, true);
    constexpr unsigned nativeActions = ActionBit(Action::Resume) | ActionBit(Action::SaveState) |
        ActionBit(Action::LoadState) | ActionBit(Action::Reset) | ActionBit(Action::EmulatorMenu) |
        ActionBit(Action::Quit);
    assert((actions.available & nativeActions) == (ActionBit(Action::Resume) | ActionBit(Action::Quit)));
    assert(actions.supported & ActionBit(Action::EmulatorMenu));
    ++menuOpens;
    if (nativeSwap) REG_POWERCNT ^= POWER_SWAP_LCDS;
    currentBrightness = 0;
    dimDampen = 0;
    bKeyboardShowing = 0;
    return 0;
}
#endif

u32 keysCurrent() { return physicalKeys; }

void swiWaitForVBlank()
{
    assert(++waits < 100);
#ifdef GIMLIDS_M3B
    const bool main = REG_DISPCNT & DISPLAY_SPR_ACTIVE;
    const bool sub = REG_DISPCNT_SUB & DISPLAY_SPR_ACTIVE;
    if (main || sub) {
        assert(c64.IsPaused() && main != sub);
        assert(sub == (!macroMode || bool(REG_POWERCNT & POWER_SWAP_LCDS)));
        assert((sub ? REG_MASTER_BRIGHT_SUB : REG_MASTER_BRIGHT) == 0);
        assert((sub ? VRAM_D_CR : VRAM_E_CR) == (0x80 | (sub ? VRAM_D_SUB_SPRITE : VRAM_E_MAIN_SPRITE)));
        const auto *const tiles = sub ? SPRITE_GFX_SUB : SPRITE_GFX;
        assert(std::any_of(tiles, tiles + 6144, [](u16 word) { return word != 0; }));
        const auto *const oam = sub ? OAM_SUB : OAM;
        assert(oam[0] == 0x4020 && oam[1] == 0xc020 && oam[2] == 0);
        assert(oam[46] == 11 * 32 && oam[48] == 0x0200);
        drewOnSub = sub;
        ++shown;
        // Dialogs are transparent at row 0 and start their border at row 30.
        if (tiles[0] == 0 && tiles[24 * 16 + 6 * 2] == 0x5555) ++dialogFrames;
    }
#endif
    physicalKeys = input.empty() ? 0 : input.front();
    if (!input.empty()) input.pop_front();
    SampleQuitShortcut();
}

u16 *bgGetMapPtr(int bg) { assert(bg == bg1b); return tileMap.data(); }
void setBrightness(int screen, int value)
{
    assert(screen == 2);
#ifdef GIMLIDS_M3C
    REG_MASTER_BRIGHT_SUB = value;
#else
    subBrightness = value;
#endif
}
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
#ifdef GIMLIDS_M3B
    std::fill_n(OAM, 512, 42);
    std::fill_n(OAM_SUB, 512, 42);
    std::fill_n(SPRITE_PALETTE, 16, 42);
    std::fill_n(SPRITE_PALETTE_SUB, 16, 42);
#endif

    if (scenario == "hold" || scenario == "hold-with-confirm-on") {
        confirmQuit = scenario == "hold-with-confirm-on";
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
#ifdef GIMLIDS_M3B
        assert(shown == 0);
#endif
    } else if (scenario == "macro-cancel") {
        macroMode = confirmQuit = true;
        physicalKeys = Chord;
        cart.dirtyFlash = 2;
#ifdef GIMLIDS_M3B
        input = DialogInput(Chord, KEY_B);
#else
        input = {Chord, Chord, 0, KEY_B, 0};
#endif
        Tick(TwoSeconds + 1);
#ifdef TEST_SHORTCUT_BYPASS
        // A menu request remains confirmable even when a hold is pending.
        RequestQuit(c64);
#else
        assert(ReadQuitFilteredKeys(physicalKeys) == 0);
#endif
        assert(!QuitAccepted() && !c64.IsPaused() && cart.attempts == 0 && fastDrive.checks == 0);
#ifndef GIMLIDS_M3B
        assert(dialogue.find("QUIT GIMLIDS?") != std::string::npos);
#else
        assert(!drewOnSub);
#endif
        assert(ReadQuitFilteredKeys(KEY_B) == KEY_B);
        CheckRestoredDisplay(0);
#ifdef TEST_SHORTCUT_BYPASS
    } else if (scenario == "shortcut-blocked") {
        macroMode = confirmQuit = true;
        fastDrive.status = DiskQuitStatus::Busy;
        physicalKeys = Chord;
        input = DialogInput(Chord, KEY_B);
        Tick(TwoSeconds + 1);
        assert(ReadMenuKeys() == 0);
        assert(!QuitAccepted() && !c64.IsPaused() && fastDrive.checks == 1 && trueDrive.checks == 0);
        CheckRestoredDisplay(0);
        fastDrive.status = DiskQuitStatus::Ready;
        physicalKeys = 0;
        Tick(1);
        physicalKeys = Chord;
        Tick(TwoSeconds);
        assert(ReadMenuKeys() == 0 && !QuitAccepted());
        Tick(1);
        assert(ReadMenuKeys() == 0 && QuitAccepted() && fastDrive.checks == 2 && trueDrive.checks == 1);
#endif
    } else if (scenario == "dual-cancel-paused") {
        confirmQuit = true;
        c64.paused = true;
        REG_POWERCNT = POWER_SWAP_LCDS;
        physicalKeys = KEY_A;
#ifdef GIMLIDS_M3B
        input = DialogInput(KEY_A, KEY_A | KEY_B);
#else
        input = {KEY_A, 0, KEY_A | KEY_B, 0};
#endif
        RequestQuit(c64);
        assert(!QuitAccepted() && c64.IsPaused() && fastDrive.checks == 0);
        CheckRestoredDisplay(POWER_SWAP_LCDS);
    } else if (scenario == "menu-confirm") {
        confirmQuit = true;
        c64.paused = true;
        physicalKeys = KEY_A;
#ifdef GIMLIDS_M3B
        input = DialogInput(KEY_A, KEY_A);
#else
        input = {KEY_A, 0, KEY_A, 0};
#endif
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
#ifdef GIMLIDS_M3B
        input = DialogInput(0, KEY_B);
#else
        input = {0, KEY_B, 0};
#endif
        RequestQuit(c64);
        assert(!QuitAccepted() && !c64.IsPaused() && cart.attempts == 2 && fastDrive.checks == 0);
#ifdef GIMLIDS_M3B
        CheckRestoredDisplay(0);
#else
        assert(dialogue.find("CARTRIDGE SAVE FAILED") != std::string::npos);
#endif
        cart.writable = true;
        RequestQuit(c64);
        assert(QuitAccepted() && cart.attempts == 3 && trueDrive.checks == 1);
    } else if (scenario == "disk-errors") {
        for (const auto status : {DiskQuitStatus::Busy, DiskQuitStatus::WriteFailed}) {
            fastDrive.status = status;
#ifdef GIMLIDS_M3B
            input = DialogInput(0, KEY_A);
#else
            input = {0, KEY_A, 0};
#endif
            RequestQuit(c64);
            assert(!QuitAccepted() && !c64.IsPaused() && trueDrive.checks == 0);
        }
#ifndef GIMLIDS_M3B
        assert(dialogue.find("CLOSE OPEN C64 DISK FILES") != std::string::npos);
        assert(dialogue.find("DISK IMAGE WRITE FAILED") != std::string::npos);
#endif
        fastDrive.status = DiskQuitStatus::Ready;
        for (const auto status : {DiskQuitStatus::Busy, DiskQuitStatus::WriteFailed}) {
            trueDrive.status = status;
#ifdef GIMLIDS_M3B
            input = DialogInput(0, KEY_B);
#else
            input = {0, KEY_B, 0};
#endif
            RequestQuit(c64);
            assert(!QuitAccepted() && !c64.IsPaused());
        }
#ifdef GIMLIDS_M3B
        CheckRestoredDisplay(0);
#else
        assert(dialogue.find("WAIT FOR TRUE DRIVE TO IDLE") != std::string::npos);
        assert(dialogue.find("TRUE DRIVE DISK WRITE FAILED") != std::string::npos);
#endif
        trueDrive.status = DiskQuitStatus::Ready;
        RequestQuit(c64);
        assert(QuitAccepted() && trueDrive.checks == 3);
#ifdef GIMLIDS_M3B
    } else if (scenario == "macro-keyboard") {
        macroMode = confirmQuit = true;
        REG_POWERCNT = POWER_SWAP_LCDS;
        input = DialogInput(0, KEY_B);
        RequestQuit(c64);
        assert(drewOnSub && !QuitAccepted() && !c64.IsPaused());
        CheckRestoredDisplay(POWER_SWAP_LCDS);
    } else if (scenario == "quick-resume") {
        c64.paused = true;
        physicalKeys = KEY_SELECT;
        assert(ReadMenuKeys() == KEY_SELECT);
        physicalKeys = QuickChord;
        assert(ReadMenuKeys() == QuickChord && shown == 0);
        physicalKeys = KEY_L | KEY_R;
        assert(ReadMenuKeys() == (KEY_L | KEY_R));
        physicalKeys = QuickChord;
        input = DialogInput(QuickChord, KEY_B);
        assert(ReadMenuKeys() == 0);
        assert(!QuitAccepted() && c64.IsPaused() && fastDrive.checks == 0);
        CheckRestoredDisplay(0);
        c64.paused = false;
        input = DialogInput(0, KEY_A);
        OpenQuickMenu(c64);
        assert(!QuitAccepted() && !c64.IsPaused() && fastDrive.checks == 0);
        CheckRestoredDisplay(0);
    } else if (scenario == "quick-quit") {
        confirmQuit = true;
        input = {
            0, 0, KEY_UP, 0, KEY_A, 0, 0, // Select Quit from the first menu.
            0, 0, KEY_B, 0, 0,             // Cancel the first confirmation.
            0, 0, KEY_A, 0, 0,             // Quit stays selected.
            0, 0, KEY_A, 0, 0,             // Accept the second confirmation.
        };
        OpenQuickMenu(c64);
        assert(QuitAccepted() && c64.IsPaused() && fastDrive.checks == 1 && trueDrive.checks == 1);
        CheckRestoredDisplay(0);
#endif
#ifdef GIMLIDS_M3C
    } else if (scenario == "snapshot-context") {
        using libmacro::Action;
        using libmacro::ActionBit;
        const auto snapshot = ActionBit(Action::SaveState) | ActionBit(Action::LoadState);
        assert(!(frontend::QuickMenuActions(c64, false).available & snapshot));
        std::strcpy(CartFilename, "demo.crt");
        assert(!(frontend::QuickMenuActions(c64, false).available & snapshot));
        mediaReady = true;
        assert((frontend::QuickMenuActions(c64, false).available & snapshot) == ActionBit(Action::SaveState));
        assert(!(frontend::QuickMenuActions(c64, true).available & snapshot));
        bDelayLoadCRT = 1;
        assert(!(frontend::QuickMenuActions(c64, false).available & snapshot));
        bDelayLoadCRT = 0;
        std::strcpy(CartFilename, "../demo.crt");
        assert(!(frontend::QuickMenuActions(c64, false).available & snapshot));
        std::memset(CartFilename, 'x', sizeof(CartFilename));
        assert(!(frontend::QuickMenuActions(c64, false).available & snapshot));
        std::memcpy(CartFilename + 248, ".crt", 5);
        assert(!(frontend::QuickMenuActions(c64, false).available & snapshot));
        std::memcpy(CartFilename + 247, ".crt", 5);
        assert((frontend::QuickMenuActions(c64, false).available & snapshot) == ActionBit(Action::SaveState));
        CartFilename[0] = 0;
        std::strcpy(TheDrivePrefs.DrivePath[0], "drive.D64");
        assert((frontend::QuickMenuActions(c64, false).available & snapshot) == ActionBit(Action::SaveState));
        c64.paused = true;
        AnswerDialog(KEY_A);
        assert(frontend::RunSnapshotAction(c64, Action::SaveState) && snapshotPath == "sav/drive.gss");
        CheckRestoredDisplay(0);
    } else if (scenario == "snapshot-actions") {
        mediaReady = true;
        macroMode = true;
        std::strcpy(CartFilename, "game.CRT");
        std::strcpy(TheDrivePrefs.DrivePath[0], "drive.d64");
        const auto beforeSaveNotice = dialogFrames;
        SelectBySteps(1);
        AnswerDialog(KEY_A);
        OpenQuickMenu(c64);
        assert(saves == 1 && loads == 0 && snapshotPath == "sav/game.gss" && !c64.IsPaused());
        assert(dialogFrames > beforeSaveNotice);
        FILE *file = std::fopen("sav/game.gss", "wb");
        assert(file && std::fclose(file) == 0);
        const auto beforeLoadNotice = dialogFrames;
        SelectBySteps(2);
        AnswerDialog(KEY_B);
        OpenQuickMenu(c64);
        assert(loads == 1 && snapshotPath == "sav/game.gss" && !c64.IsPaused());
        assert(dialogFrames > beforeLoadNotice);
        loadResult = SnapshotLoadResult::ResetAfterFailure;
        SelectBySteps(2);
        AnswerDialog(KEY_A);
        AnswerDialog(KEY_B); // Back from the reopened Quick Menu.
        OpenQuickMenu(c64);
        assert(loads == 2 && !c64.IsPaused());
        saveSuccess = false;
        SelectBySteps(1);
        AnswerDialog(KEY_A);
        AnswerDialog(KEY_B);
        OpenQuickMenu(c64);
        assert(saves == 2 && !c64.IsPaused());
        CheckRestoredDisplay(0);
    } else if (scenario == "reset-action") {
        TheDrivePrefs.TrueDrive = true;
        SelectBySteps(3);
        AnswerDialog(KEY_B);
        AnswerDialog(KEY_B);
        OpenQuickMenu(c64);
        assert(resetCalls.empty() && !c64.IsPaused());
        SelectBySteps(3);
        AnswerDialog(KEY_A);
        OpenQuickMenu(c64);
        assert(resetCalls == "CKR" && !c64.IsPaused());
        CheckRestoredDisplay(0);
    } else if (scenario == "emulator-menu") {
        macroMode = true;
        SelectEmulatorMenu();
        OpenQuickMenu(c64);
        assert(menuOpens == 1 && keyboardRestores == 1 && !bKeyboardShowing && !c64.IsPaused());
        CheckRestoredDisplay(0);
        REG_POWERCNT = POWER_SWAP_LCDS;
        bKeyboardShowing = 1;
        SelectEmulatorMenu();
        OpenQuickMenu(c64);
        assert(menuOpens == 2 && keyboardRestores == 2 && bKeyboardShowing && !c64.IsPaused());
        CheckRestoredDisplay(POWER_SWAP_LCDS);
        macroMode = false;
        nativeSwap = true;
        c64.paused = true;
        SelectEmulatorMenu();
        OpenQuickMenu(c64);
        assert(menuOpens == 3 && keyboardRestores == 3 && bKeyboardShowing && c64.IsPaused());
        CheckRestoredDisplay(0);
#endif
    } else {
        return 2;
    }
    std::printf("PASS %s\n", argv[1]);
}
