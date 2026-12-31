#include <algorithm>
#include <array>
#include <cassert>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <string_view>
#include <utility>

#include "macrofrontend.cpp"
#include "inputhelper.h"

u32 REG_DISPCNT, REG_DISPCNT_SUB, REG_DISPCAPCNT;
u16 REG_POWERCNT, REG_MASTER_BRIGHT;
u8 VRAM_E_CR;
u16 VRAM_E[32768], SPRITE_PALETTE[256], OAM[512];

namespace {
SharedData shared{};
unsigned held, frames, panelFrames, restoreCalls, mutes, unmutes, bankWrites, topPowerOffs;
int keysPressed, lastKeysPressed, keysForceReleased, repeatStartTimer, repeatTimer;
unsigned previousSample, currentSample;
bool restoreHeldInput;
unsigned pendingTasks, transferFrame, captureFrames, lightsOn;
bool awake = true, irqEnabled = true, drawingDisabled, muted;
bool failTransfer, failCapture, lidExercise, scaledBeforeLid;
const char *globalSettings, *twilightSettings;
#ifdef TEST_QUIT
bool nativeMenu, chooser, expectExit, expectPanelOnTop, failFullSave, expectNoQuitPanel;
unsigned fullSaves, autosaveUpdates, autosaveSyncs, expectedSaves, expectedSyncs;
const unsigned *inputScript;
unsigned scriptLength;
#endif
#ifdef TEST_SNAPSHOTS
unsigned stateChecks, stateSaves, stateLoads, slotRefreshes, soundRefreshes;
bool stateExists = true, stateDisappears, failSnapshot;
#endif
#ifdef TEST_NATIVE_ACTIONS
bool nativePaused, exerciseNativeMenu, nativeTargetScale, nativeMenuLid, nativeSoundOn, nativeSoundOff;
bool nativeMenuQuit;
unsigned resetRequests, nativeOpens, nativeFrames, nativeNavigations, nativeCloses;
#endif
}

volatile SharedData *sharedData = &shared;
bool soundDisabled;
volatile int dsFrameCounter;
#ifdef TEST_QUIT
bool autoSavingEnabled, gbsMode;
bool isMenuOn() { return nativeMenu; }
bool isFileChooserOn() { return chooser; }

int saveGame() { assert(muted && awake); ++fullSaves; return failFullSave ? -1 : 0; }
void updateAutosave() { assert(muted && awake); ++autosaveUpdates; }
void gameboySyncAutosave() { assert(muted && awake); ++autosaveSyncs; }

extern "C" [[noreturn]] void __wrap_exit(int status)
{
    assert(expectExit && status == 0 && !restoreCalls && !drawingDisabled && muted && !unmutes);
    if (expectNoQuitPanel) assert(panelFrames == 0);
    assert(fullSaves == expectedSaves && autosaveUpdates == expectedSyncs && autosaveSyncs == expectedSyncs);
    assert(VRAM_E_CR == (VRAM_ENABLE | VRAM_E_MAIN_SPRITE));
    std::puts("PASS SDK exit handoff");
    std::fflush(stdout);
    std::_Exit(0);
}
#endif

#ifdef TEST_NATIVE_ACTIONS
bool fastForwardKey, fastForwardMode, hyperSound = true;
u8 buttonsPressed;

void resetGameboy()
{
    assert(!drawingDisabled && !shared.scalingOn && muted && irqEnabled && VRAM_E[0] == 0x1234);
    ++resetRequests;
}

void pauseGameboy() { assert(!nativePaused); nativePaused = true; }

void displayMenu()
{
    assert(exerciseNativeMenu && nativePaused && (muted || soundDisabled) && irqEnabled);
    assert(!drawingDisabled && !shared.scalingOn && VRAM_E[0] == 0x1234);
    assert(!fastForwardKey && !fastForwardMode && buttonsPressed == 0xff && shared.hyperSound);
    ++nativeOpens;
    nativeMenu = true;
    pendingTasks = 2;
}

void updateMenu()
{
    assert(nativeMenu && nativePaused && !pendingTasks && irqEnabled && awake);
    assert(!shared.scalingOn && (muted || soundDisabled) && !resetRequests);
    assert(!(keysPressed & (KEY_A | KEY_TOUCH | KEY_SELECT)));
    if (keysPressed & KEY_R) ++nativeNavigations;
    if (!(keysPressed & KEY_B)) return;
    assert(nativeNavigations == 1);
    ++nativeCloses;
    nativeMenu = nativePaused = false;
    if (nativeSoundOn) {
        soundDisabled = false;
        muted = true;  // Native Sound setting starts by muting the channels.
    }
    if (nativeSoundOff) soundDisabled = true;
    shared.scalingOn = nativeTargetScale;
    pendingTasks = 2;  // Native close schedules the route for the current options.
}
#endif

#ifdef TEST_SNAPSHOTS
int stateNum = 7;

bool checkStateExists(int slot)
{
    assert(slot == stateNum && (muted || soundDisabled) && !drawingDisabled && !shared.scalingOn);
    ++stateChecks;
    return stateExists && (!stateDisappears || stateChecks == 1);
}

bool saveState(int slot)
{
    assert(slot == stateNum && !drawingDisabled && !shared.scalingOn && muted && irqEnabled);
    assert(VRAM_E[0] == 0x1234);
    ++stateSaves;
    return !failSnapshot;
}

int loadState(int slot, bool reportError)
{
    assert(slot == stateNum && drawingDisabled && !shared.scalingOn &&
           (muted || soundDisabled) && irqEnabled && !reportError);
    assert(VRAM_E[0] == 0x1234);
    ++stateLoads;
    return failSnapshot ? 1 : 0;
}

void refreshSND()
{
    assert(!drawingDisabled && shared.scalingOn && !pendingTasks && irqEnabled && (muted || soundDisabled));
    ++soundRefreshes;
    if (!soundDisabled) muted = false;  // Native channel writes replace the temporary mute.
}

void setMenuOption(const char *name, int slot)
{
    assert(std::string_view(name) == "State Slot" && slot == stateNum);
    ++slotRefreshes;
}
#endif

extern "C" FILE *__wrap_fopen(const char *path, const char *mode)
{
    assert(std::strcmp(mode, "r") == 0);
    const char *content = nullptr;
    if (std::string_view(path) == "/_nds/libmacro/settings.ini") content = globalSettings;
    else if (std::string_view(path) == "/_nds/TWiLightMenu/settings.ini") content = twilightSettings;
    else assert(std::string_view(path) == "/_nds/libmacro/settings.bak");
    if (!content) {
        errno = ENOENT;
        return nullptr;
    }
    FILE *fixture = std::tmpfile();
    assert(fixture);
    std::fputs(content, fixture);
    std::rewind(fixture);
    return fixture;
}

unsigned keysCurrent() { return held | (awake ? 0u : KEY_LID); }
unsigned keysHeld() { return currentSample; }
unsigned keysDown() { return currentSample & ~previousSample; }
void scanKeys() { previousSample = currentSample; currentSample = keysCurrent(); }
int mapGbKey(int key) { return key == KEY_MENU ? KEY_R : 0; }
void forceReleaseKey(int key) { keysForceReleased |= key; keysPressed &= ~key; }

#include "native-input.inc"
void lcdMainOnBottom() { REG_POWERCNT &= ~POWER_SWAP_LCDS; }
void lcdMainOnTop() { REG_POWERCNT |= POWER_SWAP_LCDS; }
void powerOff(int lights)
{
    lightsOn &= ~unsigned(lights);
    if (lights == PM_BACKLIGHT_TOP) ++topPowerOffs;
}
int enterCriticalSection() { return std::exchange(irqEnabled, false); }
void leaveCriticalSection(int previous) { irqEnabled = previous; }
bool dmaBusy(int) { return false; }
void vramSetBankE(u8 bank)
{
    assert(drawingDisabled && !pendingTasks && !shared.scalingOn && !shared.scaleTransferReady);
    assert(!(REG_DISPCAPCNT & DCAP_ENABLE));
    VRAM_E_CR = VRAM_ENABLE | bank;
    ++bankWrites;
}

bool displayTasksPending() { return pendingTasks != 0; }
bool suspendGuestDrawing() { return std::exchange(drawingDisabled, true); }
void restoreGuestDrawing(bool disabled) { drawingDisabled = disabled; }
bool isSoundMuted() { return muted; }
void muteSND() { assert(!muted && awake); muted = true; ++mutes; }
void unmuteSND()
{
#ifdef TEST_SNAPSHOTS
    assert(muted || soundRefreshes);
#else
    assert(muted);
#endif
    assert(awake && !pendingTasks && !drawingDisabled);
    muted = false;
    ++unmutes;
}

void updateScreens(bool wait)
{
    assert(!wait && awake && !drawingDisabled && VRAM_E_CR == (VRAM_ENABLE | VRAM_E_MAIN_SPRITE));
    ++restoreCalls;
    shared.scalingOn = 1;
    pendingTasks = 2;
}

void swiWaitForVBlank()
{
    assert(irqEnabled && ++frames < 200);
    dsFrameCounter = dsFrameCounter + 1;
    if (pendingTasks) --pendingTasks;
#ifdef TEST_NATIVE_ACTIONS
    if (exerciseNativeMenu && nativeMenu) {
        ++nativeFrames;
        if (nativeMenuQuit) {
            held = nativeFrames <= 3 ? 0 : KEY_L | KEY_R | KEY_DOWN | KEY_B;
            macrofrontend::SampleQuitShortcut();
        }
        else if (nativeFrames <= 3) held = KEY_A | KEY_TOUCH;
        else if (nativeFrames == 4 && nativeMenuLid) {
            awake = false;
            macrofrontend::LidChanged(true);
        }
        else if (nativeFrames == 5 && nativeMenuLid) {
            awake = true;
            held = KEY_A;
            macrofrontend::LidChanged(false);
        }
        else if (nativeFrames == 4) held = 0;
        else if (nativeFrames == 6) held = 0;
        else if (nativeFrames == 7) held = KEY_R;
        else if (nativeFrames == 9) held = KEY_B;
        else held = 0;
    }
    if (exerciseNativeMenu && nativeCloses) held = KEY_B | KEY_TOUCH;
#endif
    if (captureFrames && !failCapture && --captureFrames == 0) REG_DISPCAPCNT &= ~DCAP_ENABLE;
    if (shared.scalingOn && !restoreCalls) {
        if (++transferFrame == 2 && !failTransfer) {
            // ARM7 clears the marker once DMA completes. Capture is still live.
            shared.scaleTransferReady = 0;
            REG_DISPCAPCNT |= DCAP_ENABLE;
            captureFrames = 2;
        }
        macrofrontend::FinishScaleHandoff();
    }
    if (restoreHeldInput && panelFrames >= 3 && drawingDisabled && !(REG_DISPCNT & DISPLAY_SPR_ACTIVE))
        held = KEY_A | KEY_TOUCH;
    if (!drawingDisabled || !(REG_DISPCNT & DISPLAY_SPR_ACTIVE)) return;
    assert(!shared.scalingOn && !(REG_DISPCAPCNT & DCAP_ENABLE));

    ++panelFrames;
#ifdef TEST_QUIT
    if (inputScript) {
        assert(panelFrames <= scriptLength);
        assert(bool(REG_POWERCNT & POWER_SWAP_LCDS) == expectPanelOnTop);
        held = inputScript[panelFrames - 1];
        return;
    }
#endif
    if (lidExercise) {
        if (panelFrames == 2) {
            awake = false;
            scaledBeforeLid = shared.scalingOn;
            shared.scalingOn = 0;
            macrofrontend::LidChanged(true);
        }
        if (panelFrames == 3) {
            awake = true;
            shared.scalingOn = scaledBeforeLid;
            held = KEY_A;
            macrofrontend::LidChanged(false);
        }
        if (panelFrames == 5) held = 0;
        if (panelFrames == 6) held = KEY_B;
        if (panelFrames == 7) held = 0;
    }
    else {
        if (panelFrames == 1) held = 0;
        if (panelFrames == 2) held = KEY_A;
        if (panelFrames == 3) held = 0;
    }
}

void preferencesAndInput()
{
    using namespace macrofrontend;
    const unsigned shoulders = KEY_L | KEY_R;
    const unsigned chord = shoulders | KEY_SELECT;
    LoadPreferences();
    assert(!MacroMode() && EffectiveScreen(0) == 0);
    twilightSettings = "[SRLOADER]\nMACRO_MODE=1\n";
    LoadPreferences();
    assert(MacroMode() && EffectiveScreen(0) == 1 && topPowerOffs == 1);
    globalSettings = "[meta]\nformat_version=1\n[global]\nmacro_mode=off\n";
    LoadPreferences();
    assert(!MacroMode() && EffectiveScreen(0) == 0);
    globalSettings = "[meta]\nformat_version=1\n[global]\nmacro_mode=on\n";
    LoadPreferences();
    REG_DISPCNT = 1u << 16;
    assert(GameplayTouchVisible());
    pendingTasks = 1;
    assert(!GameplayTouchVisible());
    pendingTasks = 0;
    REG_DISPCNT = 0;
    assert(!GameplayTouchVisible());

    assert(!CheckMenuInput(KEY_R, KEY_R, true, true).suppressR);
    assert(!CheckMenuInput(KEY_SELECT, KEY_SELECT, true, true).open);
    assert(!CheckMenuInput(chord, shoulders, true, true).open);
    assert(!CheckMenuInput(chord | KEY_START, KEY_SELECT, true, true).open);
    assert(!CheckMenuInput(shoulders, shoulders, true, true).suppressR);
    assert(!CheckMenuInput(shoulders, KEY_R, false, true).suppressR);
    assert(CheckMenuInput(shoulders, KEY_R, true, true).suppressR);
    assert(CheckMenuInput(shoulders, 0, true, true).suppressR);
    assert(CheckMenuInput(chord, KEY_SELECT, true, true).open);
    assert(!CheckMenuInput(chord, 0, true, true).replayR);
    assert(CheckMenuInput(shoulders, KEY_R, true, true).suppressR);
    assert(CheckMenuInput(KEY_L, 0, true, true).replayR);
    assert(!CheckMenuInput(KEY_L, 0, true, true).replayR);
    assert(CheckMenuInput(shoulders, KEY_R, true, true).suppressR);
    assert(!CheckMenuInput(KEY_L, 0, true, false).replayR);
    assert(!CheckMenuInput(chord, KEY_SELECT, true, false).open);
    assert(!CheckMenuInput(chord | KEY_LID, KEY_SELECT, true, true).open);
    assert(CheckMenuInput(chord | KEY_TOUCH, KEY_SELECT, true, true).open);
}

void nativeInputRelease()
{
    const unsigned shoulders = KEY_L | KEY_R;
    VRAM_E_CR = VRAM_ENABLE | VRAM_E_MAIN_SPRITE;
    REG_DISPCNT = 1u << 16;
    // Native readKeys() tracks consecutive physical samples before the hook.
    currentSample = KEY_L;
    held = shoulders;
    keysPressed = KEY_L;
    readKeys();
    assert(!serviceQuickMenuInput(true) && (lastKeysPressed & KEY_R));
    held = shoulders | KEY_SELECT;
    readKeys();
    restoreHeldInput = true;
    repeatStartTimer = repeatTimer = 8;
    assert(serviceQuickMenuInput(true));
    assert(!keysPressed && !lastKeysPressed && !repeatStartTimer && !repeatTimer);
    assert(keysForceReleased == int(KEY_A | KEY_TOUCH));
}

void bufferedTiles()
{
#ifdef TEST_THEME_ADAPTER
    const auto defaultPalette = libmacro::ActivePanelPalette();
    globalSettings = "[meta]\nformat_version=1\n[global]\ntheme=green\n";
    macrofrontend::LoadPreferences();
    assert(libmacro::ActivePanelPalette() != defaultPalette);
    std::fill_n(SPRITE_PALETTE, 256, 0x5ca1);
#endif
    VRAM_E_CR = VRAM_ENABLE | VRAM_E_MAIN_SPRITE;
    REG_DISPCNT = 1u << 16;
    std::array<std::uint8_t, libmacro::PanelWidth * libmacro::PanelHeight> pixels{};
    {
        macrofrontend::Overlay overlay(false);
#ifdef TEST_THEME_ADAPTER
        const auto &colors = libmacro::ActivePanelPalette();
        assert(std::equal(colors.begin(), colors.end(), SPRITE_PALETTE));
        assert(SPRITE_PALETTE[colors.size()] == 0x5ca1);
#endif
        pixels.fill(1);
        macrofrontend::Present(pixels.data());
        assert(REG_DISPCNT & DISPLAY_SPR_ACTIVE);
        assert(VRAM_E[0] == 0x1111 && OAM[2] == 0);
        pixels.fill(2);
        macrofrontend::Present(pixels.data());
        assert(panelFrames == 1);  // Sprites stayed enabled during the flip's VBlank.
        assert(REG_DISPCNT & DISPLAY_SPR_ACTIVE);
        assert(VRAM_E[0] == 0x1111 && VRAM_E[macrofrontend::PageWords] == 0x2222);
        assert(OAM[2] == macrofrontend::TilesPerPage);
    }
    assert(!(REG_DISPCNT & DISPLAY_SPR_ACTIVE) && VRAM_E[0] == 0 && OAM[2] == 0);
#ifdef TEST_THEME_ADAPTER
    assert(std::all_of(SPRITE_PALETTE, SPRITE_PALETTE + 256, [](u16 word) { return word == 0x5ca1; }));
#endif
}

namespace native_display {
constexpr unsigned BottomLight = 1u << 3;
const int backlights[] = {PM_BACKLIGHT_TOP, BottomLight};
int gameScreen, singleScreenMode;
bool fpsOutput, timeOutput, consoleDebugOutput;
void (*pending)();
unsigned refreshed;

bool isMenuOn() { return false; }
bool isFileChooserOn() { return false; }
void refreshScaleMode() { ++refreshed; }
void powerOn(int lights) { lightsOn |= unsigned(lights); }
void doAtVBlank(void (*task)()) { assert(!pending); pending = task; }

#include "native-display.inc"

void dispatch() { std::exchange(pending, nullptr)(); }
}

void nativeDisplayCallbacks()
{
    using namespace native_display;
    globalSettings = "[meta]\nformat_version=1\n[global]\nmacro_mode=on\n";
    lightsOn = PM_BACKLIGHT_TOP | BottomLight;
    macrofrontend::LoadPreferences();
    assert(lightsOn == BottomLight && native_display::gameScreen == 0 && !native_display::singleScreenMode);
    enableConsoleBacklight2();
    assert(lightsOn == BottomLight);

    shared.scalingOn = 1;
    REG_DISPCNT = 1u << 16;
    setupScaledScreens1();
    assert(pending == setupScaledScreens2 && refreshed == 0);
    macrofrontend::LidChanged(true);
    dispatch();
    assert(pending == setupScaledScreens1 && refreshed == 0 && REG_DISPCNT == (1u << 16));
    dispatch();
    assert(pending == setupScaledScreens1 && refreshed == 0);
    macrofrontend::LidChanged(false);
    dispatch();
    assert(pending == setupScaledScreens2);
    dispatch();
    assert(refreshed == 1 && (REG_POWERCNT & POWER_SWAP_LCDS));
    assert(lightsOn == BottomLight && native_display::gameScreen == 0 && !native_display::singleScreenMode);

    setupScaledScreens1();
    shared.scalingOn = 0;
    dispatch();
    assert(refreshed == 1);  // A stale scaled callback cannot re-route scanout.
}

void menuSession(std::string_view scenario)
{
    const bool scaled = scenario != "unscaled-muted" && scenario != "bank-conflict";
    failTransfer = scenario == "peer-timeout";
    failCapture = scenario == "capture-timeout";
    lidExercise = scenario == "lid-releases-wake-keys";
    const bool conflict = scenario == "bank-conflict";
    muted = !scaled;
    soundDisabled = scenario == "sound-off";
    shared.scalingOn = scaled;
    shared.scaleTransferReady = scaled;
    pendingTasks = scaled ? 2 : 0;
    REG_DISPCNT = DISPLAY_WIN0_ON | (scaled ? 0u : (1u << 16));
    REG_DISPCNT_SUB = scaled ? (1u << 16) : 0u;
    REG_POWERCNT = scaled ? POWER_SWAP_LCDS : 0;
    REG_MASTER_BRIGHT = 0x4004;
    VRAM_E_CR = VRAM_ENABLE | (conflict ? VRAM_E_LCD : VRAM_E_MAIN_SPRITE);
    for (unsigned i = 0; i < std::size(VRAM_E); ++i) VRAM_E[i] = i ^ 0x4567;
    for (unsigned i = 0; i < std::size(OAM); ++i) OAM[i] = i ^ 0x6789;
    for (unsigned i = 0; i < std::size(SPRITE_PALETTE); ++i) SPRITE_PALETTE[i] = i ^ 0x2345;
    const auto originalTile = std::to_array(VRAM_E);
    const auto originalOam = std::to_array(OAM);
    const auto originalPalette = std::to_array(SPRITE_PALETTE);
    const u32 originalControl = REG_DISPCNT, originalSub = REG_DISPCNT_SUB;
    const u16 originalPower = REG_POWERCNT;
    const u8 originalBank = VRAM_E_CR;
    held = KEY_L | KEY_R | KEY_SELECT;

    macrofrontend::RunMenu();

    assert(!pendingTasks && !drawingDisabled && irqEnabled);
    assert(shared.scalingOn == scaled);
    assert(REG_DISPCNT == originalControl && REG_DISPCNT_SUB == originalSub && REG_POWERCNT == originalPower);
    assert(REG_MASTER_BRIGHT == 0x4004 && VRAM_E_CR == originalBank);
    assert(std::equal(originalTile.begin(), originalTile.end(), VRAM_E));
    assert(std::equal(originalOam.begin(), originalOam.end(), OAM));
    assert(std::equal(originalPalette.begin(), originalPalette.end(), SPRITE_PALETTE));
    const bool shown = !failTransfer && !failCapture && !conflict;
    assert((bankWrites == 4) == shown);
    assert((panelFrames != 0) == shown);
    assert(restoreCalls == (scaled && !failTransfer ? 1u : 0u));
    assert(mutes == (shown && scaled && !soundDisabled ? 1u : 0u));
    assert(mutes == unmutes && muted == !scaled);
    if (lidExercise) assert(panelFrames >= 7 && awake);
}

#ifdef TEST_QUIT
template<unsigned Size>
void UseScript(const unsigned (&script)[Size])
{
    inputScript = script;
    scriptLength = Size;
}

void ActionSession(bool nativeConsole, bool scaled)
{
    VRAM_E_CR = VRAM_ENABLE | VRAM_E_MAIN_SPRITE;
    VRAM_E[0] = 0x1234;
    REG_DISPCNT = nativeConsole || scaled ? 0 : (1u << 16);
    REG_DISPCNT_SUB = nativeConsole || scaled ? (1u << 16) : 0;
    REG_POWERCNT = nativeConsole || scaled ? POWER_SWAP_LCDS : 0;
    shared.scalingOn = shared.scaleTransferReady = scaled;
}

void QuitCase(std::string_view scenario)
{
    using namespace macrofrontend;
    const bool off = scenario == "quit-native-off";
    const bool nativeConsoleOnTop = scenario == "quit-native-dual-cancel";
    nativeMenu = off || scenario == "quit-native-cancel" || nativeConsoleOnTop;
    chooser = scenario == "quit-chooser";
    const bool quickConfirm = scenario == "quit-quick-confirm";
    const bool quickCancel = scenario == "quit-quick-cancel";
    const bool blocked = scenario == "quit-shortcut-blocked";
    const bool shortcut = scenario == "quit-shortcut" || blocked;
    failFullSave = blocked;
    autoSavingEnabled = (shortcut && !blocked) || quickConfirm;
    expectedSyncs = quickConfirm;
    expectedSaves = off;
    expectExit = off || quickConfirm || chooser;
#ifdef TEST_SHORTCUT_BYPASS
    if (shortcut && !blocked) {
        expectExit = expectNoQuitPanel = true;
        expectedSyncs = 1;
    }
#endif
    globalSettings = off || chooser ? nullptr : "[meta]\nformat_version=1\n[global]\nconfirm_quit=on\n";
    LoadPreferences();
    ActionSession(nativeMenu || chooser, quickConfirm);
    if (nativeConsoleOnTop) {
        expectPanelOnTop = true;
        REG_POWERCNT = 0;
    }
    const u16 originalRoute = REG_POWERCNT;
    if (shortcut) {
        constexpr unsigned chord = KEY_L | KEY_R | KEY_DOWN | KEY_B;
        held = chord;
        for (int i = 0; i < 120; ++i) {
            SampleQuitShortcut();
            readKeys();
            assert(!QuitRequested() && !keysPressed);
        }
        LidChanged(true);
        SampleQuitShortcut();
        LidChanged(false);
        for (int i = 0; i < 120; ++i) SampleQuitShortcut();
        assert(!QuitRequested());
        SampleQuitShortcut();
        const unsigned script[] = {0, KEY_B, 0, 0};
        UseScript(script);
        assert(serviceQuickMenuInput(true));
        held = chord;
        for (int i = 0; i < 120; ++i) SampleQuitShortcut();
        assert(!QuitRequested());
    }
    else if (quickConfirm || quickCancel) {
        const unsigned script[] = {KEY_UP, 0, KEY_A, 0, 0, quickConfirm ? KEY_A : KEY_B, 0, 0, KEY_B, 0, 0};
        UseScript(script);
        RunMenu();
    }
    else {
        const unsigned script[] = {0, KEY_B, 0, 0};
        UseScript(script);
        RequestQuit();
    }

    assert(!expectExit && fullSaves == unsigned(blocked) && !autosaveSyncs && !drawingDisabled && !muted);
    assert(VRAM_E[0] == 0x1234 && mutes == 1 && unmutes == 1);
    if (nativeMenu) assert(REG_POWERCNT == originalRoute && REG_DISPCNT_SUB == (1u << 16));
}
#endif

#ifdef TEST_SNAPSHOTS
void SnapshotCase(std::string_view scenario)
{
    const bool save = scenario == "snapshot-save" || scenario == "snapshot-save-failed";
    const bool preMuted = scenario == "snapshot-load-muted";
    soundDisabled = scenario == "snapshot-load-sound-off";
    const bool load = scenario == "snapshot-load" || scenario == "snapshot-load-failed" || preMuted || soundDisabled;
    muted = preMuted;
    const bool secondRow = !save;
    stateExists = scenario != "snapshot-missing";
    stateDisappears = scenario == "snapshot-disappeared";
    failSnapshot = scenario == "snapshot-save-failed" || scenario == "snapshot-load-failed";
    ActionSession(false, true);
    const unsigned script[] = {
        KEY_DOWN, 0, secondRow ? KEY_DOWN : KEY_A, 0, KEY_A, 0,
        load && !failSnapshot ? KEY_A : KEY_B, 0, KEY_B, 0, 0, 0,
    };
    UseScript(script);
    macrofrontend::RunMenu();
    assert(stateSaves == unsigned(save) && slotRefreshes == unsigned(save) && stateLoads == unsigned(load));
    assert(stateChecks == (load || stateDisappears ? 2u : 1u));
#ifdef TEST_SNAPSHOT_RESULT
    const bool showedResult = save || load || stateDisappears;
#else
    const bool showedResult = failSnapshot || stateDisappears;
#endif
    assert(bankWrites == (showedResult ? 8u : 4u));
    assert(soundRefreshes == unsigned(load && !failSnapshot));
    assert(restoreCalls == 1 && mutes == unsigned(!soundDisabled) && unmutes == unsigned(!preMuted && !soundDisabled));
    assert(muted == preMuted && shared.scalingOn);
}
#endif

#ifdef TEST_NATIVE_ACTIONS
void NativeActionCase(std::string_view scenario)
{
    const bool reset = scenario.starts_with("reset-");
    const bool confirm = scenario == "reset-confirm";
    const bool scaled = scenario != "native-menu-scale-on";
    nativeTargetScale = scenario != "native-menu-scale-off";
    nativeMenuLid = scenario == "native-menu-lid";
    const bool preMuted = scenario == "native-menu-pre-muted";
    nativeSoundOn = scenario == "native-menu-sound-on";
    nativeSoundOff = scenario == "native-menu-sound-off";
    exerciseNativeMenu = !reset;
    nativeMenuQuit = scenario == "native-menu-quit";
#ifdef TEST_SHORTCUT_BYPASS
    if (nativeMenuQuit) {
        globalSettings = "[meta]\nformat_version=1\n[global]\nconfirm_quit=on\n";
        macrofrontend::LoadPreferences();
    }
#endif
    expectExit = nativeMenuQuit;
    expectedSaves = nativeMenuQuit;
    muted = preMuted;
    soundDisabled = nativeSoundOn;
    fastForwardKey = fastForwardMode = true;
    ActionSession(false, scaled);
    const unsigned resetScript[] = {
        0, KEY_DOWN, 0, KEY_DOWN, 0, KEY_DOWN, 0, KEY_A, 0, 0,
        confirm ? KEY_A : KEY_B, 0, 0, KEY_B, 0, 0,
    };
#ifdef TEST_OPTIONS_PAGE
    const unsigned menuScript[] = {0, libmacro::key::X, 0, KEY_UP, 0, KEY_A, 0, 0};
#else
    const unsigned menuScript[] = {0, KEY_UP, 0, KEY_UP, 0, KEY_A, 0, 0};
#endif
    if (reset) UseScript(resetScript);
    else UseScript(menuScript);
    held = KEY_L | KEY_R | KEY_SELECT;
    readKeys();
    assert(serviceQuickMenuInput(true));
    assert(!pendingTasks && !drawingDisabled && !nativeMenu && !nativePaused && irqEnabled);
    assert(stateSaves == 0 && stateLoads == 0 && resetRequests == unsigned(confirm));
    assert(nativeOpens == unsigned(!reset) && nativeCloses == nativeOpens);
    assert(restoreCalls == unsigned(reset) && shared.scalingOn == (reset || nativeTargetScale));
    assert(soundDisabled == nativeSoundOff && muted == (preMuted || nativeSoundOff));
    assert(bankWrites == 4 && VRAM_E[0] == 0x1234);
    if (!reset) {
        assert(keysPressed == 0 && keysForceReleased == int(KEY_B | KEY_TOUCH));
        readKeys();
        assert(!keysPressed);
        held = 0;
        readKeys();
        held = KEY_B;
        readKeys();
        assert(keysPressed == int(KEY_B));
    }
}
#endif

int main(int argc, char **argv)
{
    assert(argc == 2);
    const std::string_view scenario = argv[1];
    if (scenario == "preferences-and-chord") preferencesAndInput();
    else if (scenario == "native-input-release") nativeInputRelease();
    else if (scenario == "buffered-tiles") bufferedTiles();
    else if (scenario == "native-display-callbacks") nativeDisplayCallbacks();
#ifdef TEST_QUIT
    else if (scenario.starts_with("quit-")) QuitCase(scenario);
#endif
#ifdef TEST_SNAPSHOTS
    else if (scenario.starts_with("snapshot-")) SnapshotCase(scenario);
#endif
#ifdef TEST_NATIVE_ACTIONS
    else if (scenario.starts_with("reset-") || scenario.starts_with("native-menu-")) NativeActionCase(scenario);
#endif
    else menuSession(scenario);
    std::printf("PASS %s\n", argv[1]);
}
