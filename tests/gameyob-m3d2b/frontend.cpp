#include <algorithm>
#include <array>
#include <cassert>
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
}

volatile SharedData *sharedData = &shared;
bool soundDisabled;

extern "C" FILE *__wrap_fopen(const char *path, const char *mode)
{
    assert(std::strcmp(mode, "r") == 0);
    const char *content = nullptr;
    if (std::string_view(path) == "/_nds/libmacro/settings.ini") content = globalSettings;
    else if (std::string_view(path) == "/_nds/TWiLightMenu/settings.ini") content = twilightSettings;
    else assert(false);
    if (!content) return nullptr;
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
void unmuteSND() { assert(muted && awake && !pendingTasks && !drawingDisabled); muted = false; ++unmutes; }

void updateScreens(bool wait)
{
    assert(!wait && awake && !drawingDisabled && VRAM_E_CR == (VRAM_ENABLE | VRAM_E_MAIN_SPRITE));
    ++restoreCalls;
    shared.scalingOn = 1;
    pendingTasks = 2;
}

void swiWaitForVBlank()
{
    assert(irqEnabled && ++frames < 40);
    if (pendingTasks) --pendingTasks;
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
    scanKeys();
    keysPressed = held;
    lastKeysPressed = KEY_L;
    assert(!serviceQuickMenuInput(true) && (lastKeysPressed & KEY_R));
    held = shoulders | KEY_SELECT;
    scanKeys();
    restoreHeldInput = true;
    repeatStartTimer = repeatTimer = 8;
    assert(serviceQuickMenuInput(true));
    assert(!keysPressed && !lastKeysPressed && !repeatStartTimer && !repeatTimer);
    assert(keysForceReleased == int(KEY_A | KEY_TOUCH));
}

void bufferedTiles()
{
    VRAM_E_CR = VRAM_ENABLE | VRAM_E_MAIN_SPRITE;
    REG_DISPCNT = 1u << 16;
    std::array<std::uint8_t, libmacro::PanelWidth * libmacro::PanelHeight> pixels{};
    {
        macrofrontend::Overlay overlay(false);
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

int main(int argc, char **argv)
{
    assert(argc == 2);
    const std::string_view scenario = argv[1];
    if (scenario == "preferences-and-chord") preferencesAndInput();
    else if (scenario == "native-input-release") nativeInputRelease();
    else if (scenario == "buffered-tiles") bufferedTiles();
    else if (scenario == "native-display-callbacks") nativeDisplayCallbacks();
    else menuSession(scenario);
    std::printf("PASS %s\n", argv[1]);
}
