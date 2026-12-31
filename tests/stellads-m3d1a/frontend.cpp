// Test the renderer with multiple presentations while gameplay exposes only Resume.
#include "MacroFrontend.cpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <string_view>
#include <vector>

u16 REG_POWERCNT = 1u << 15;
u32 REG_IE = IRQ_TIMER2;
u32 REG_DISPCNT = 0x80140a05;
u32 REG_DISPCAPCNT = 0;
u16 REG_MASTER_BRIGHT = 0x4010;
u8 VRAM_E_CR = VRAM_ENABLE | VRAM_E_LCD;
u16 VRAM_E[32768], OAM[512], SPRITE_PALETTE[256];

namespace {
constexpr u16 MainTop = 1u << 15;
constexpr u16 Quick = KEY_L | KEY_R | KEY_SELECT;
constexpr u16 Swap = KEY_L | KEY_R | KEY_A;
constexpr u16 QuitKeys = KEY_L | KEY_R | KEY_DOWN | KEY_B;
const char *globalIni = nullptr;
const char *launcherIni = nullptr;
u16 held = 0;
u16 dismiss = KEY_A;
unsigned upperOffCalls = 0;
unsigned menuFrame = 0;
unsigned waits = 0;
bool dmaPending = false;
bool injectLateInput = false;
bool touchDuringSwap = false;
bool expectOverlayBottom = false;
void (*onVBlank)() = nullptr;
std::vector<unsigned> volume;
bool saveKeyBusy = false;
bool hasSave = true;
#ifdef TEST_SNAPSHOT_RESULT
bool snapshotOk = true;
#endif
unsigned saves = 0, loads = 0, resets = 0, nativePanels = 0;
bool lateNativeInput = false;
unsigned screenshots = 0;

void NativeSnapshotPoll(u16 keys_pressed)
{
    constexpr int CTR_QUADTARI = 1, CTR_BUMPBASH = 2;
    struct {
        int controllerType = 0, yOffset = 0, xOffset = 0, yScale = 100, xStretch = 0;
    } myCartInfo;
    [[maybe_unused]] bool bScreenRefresh = false;
    const auto dsPrintValue = [](int, int, int, const char *) {};
    const auto screenshot = [] { ++screenshots; };
#define WAITVBL
#include "native-screenshot.inc"
#undef WAITVBL
}
unsigned busyChecks = 0;
std::vector<std::vector<u16>> answers;
unsigned displayedPanels = 0;
unsigned nextAnswer = 0;
u16 lastTile = 0xffff;

void FeedVisiblePanels()
{
    if (!(REG_DISPCNT & DISPLAY_SPR_ACTIVE)) {
        lastTile = 0xffff;
        return;
    }
    assert(!(REG_IE & IRQ_TIMER2));
    if (OAM[2] != lastTile) {
        lastTile = OAM[2];
        ++displayedPanels;
        nextAnswer = 0;
    }
    const auto &keys = answers.at(displayedPanels - 1);
    if (nextAnswer < keys.size()) held = keys[nextAnswer++];
}

u16 Input(u16 raw, bool opened = false)
{
    held = raw;
    assert(macro_frontend::HandleGameplayInput(raw) == opened);
    return raw;
}

void CheckMenu(bool macro, bool muted, u16 answer, bool mainOnBottom = false)
{
    globalIni = macro ? "[meta]\nformat_version=1\n[global]\nmacro_mode=on\n" : nullptr;
    macro_frontend::LoadPreferences();
    dismiss = answer;
    if (mainOnBottom) {
        if (macro) macro_frontend::ShowGame();
        else macro_frontend::NativeSwapScreens();
    }
    expectOverlayBottom = macro || mainOnBottom;
    injectLateInput = true;
    dmaPending = true;
    REG_DISPCAPCNT = DCAP_ENABLE;
    REG_IE = muted ? 0x80 : (IRQ_TIMER2 | 0x80);

    for (unsigned i = 0; i < 32768; ++i) VRAM_E[i] = i ^ 0x1eaf;
    for (unsigned i = 0; i < 512; ++i) OAM[i] = i ^ 0xa051;
    for (unsigned i = 0; i < 256; ++i) SPRITE_PALETTE[i] = i ^ 0x5ca1;
    const auto control = REG_DISPCNT;
    const auto brightness = REG_MASTER_BRIGHT;
    const auto route = REG_POWERCNT;
    const auto irq = REG_IE;

    assert(Input(KEY_SELECT) == KEY_SELECT);
    assert(Input(Quick) == Quick);
    Input(0);
    assert(Input(Quick | KEY_START) == (Quick | KEY_START));
    Input(0);
    assert(Input(KEY_L | KEY_R) == (KEY_L | KEY_R));
    assert(Input(Quick | KEY_TOUCH, true) == 0);
    assert(menuFrame == 3 && waits > menuFrame);
    assert(REG_POWERCNT == route && REG_DISPCNT == control && REG_MASTER_BRIGHT == brightness);
    assert(REG_IE == irq && VRAM_E_CR == (VRAM_ENABLE | VRAM_E_LCD));
    assert(volume == (muted ? std::vector<unsigned>{} : std::vector<unsigned>{0, 127}));
    for (unsigned i = 0; i < 32768; ++i) assert(VRAM_E[i] == (i ^ 0x1eaf));
    for (unsigned i = 0; i < 512; ++i) assert(OAM[i] == (i ^ 0xa051));
    for (unsigned i = 0; i < 256; ++i) assert(SPRITE_PALETTE[i] == (i ^ 0x5ca1));
    assert(Input(KEY_B | KEY_TOUCH) == 0);
    assert(Input(KEY_B) == 0);
    Input(0);
    const u16 freshTouch = macro && mainOnBottom ? 0 : KEY_TOUCH;
    assert(Input(KEY_B | KEY_TOUCH) == (KEY_B | freshTouch));
}

void CheckSwapTouch()
{
    globalIni = "[meta]\nformat_version=1\n[global]\nmacro_mode=on\n";
    macro_frontend::LoadPreferences();
    macro_frontend::ShowGame();
    touchDuringSwap = true;
    assert(Input(Swap) == Swap && REG_POWERCNT == MainTop);
    assert(!touchDuringSwap && (held & KEY_TOUCH));
    assert(Input(KEY_TOUCH) == 0);
    Input(0);
    assert(Input(KEY_TOUCH) == KEY_TOUCH);
}

void CheckPage(int page, u16 color)
{
    constexpr int wordsPerPage = 6144;
    const auto *start = VRAM_E + page * wordsPerPage;
    assert(std::all_of(start, start + wordsPerPage, [color](u16 word) { return word == color; }));
}

void CheckPageVisible(int page, u16 color)
{
    assert(REG_DISPCNT & DISPLAY_SPR_ACTIVE);
    assert(VRAM_E_CR == (VRAM_ENABLE | VRAM_E_MAIN_SPRITE));
    for (int sprite = 0; sprite < 6; ++sprite) {
        assert(OAM[sprite * 4 + 2] == page * 384 + sprite * 64);
    }
    CheckPage(page, color);
}

void CheckBufferedPresentations()
{
#ifdef TEST_THEME_ADAPTER
    globalIni = "[meta]\nformat_version=1\n[global]\ntheme=high_contrast\n";
    macro_frontend::LoadPreferences();
#endif
    std::fill_n(VRAM_E, 32768, 0x7777);
    std::fill_n(OAM, 512, 0xa051);
    std::fill_n(SPRITE_PALETTE, 256, 0x5ca1);
    const auto control = REG_DISPCNT;
    const auto brightness = REG_MASTER_BRIGHT;
    const auto route = REG_POWERCNT;
    std::array<std::uint8_t, libmacro::PanelWidth * libmacro::PanelHeight> pixels;
    {
        const macro_frontend::MainOverlay overlay;
#ifdef TEST_THEME_ADAPTER
        const auto &colors = libmacro::ActivePanelPalette();
        assert(std::equal(colors.begin(), colors.end(), SPRITE_PALETTE));
        assert(SPRITE_PALETTE[libmacro::panel::SelectedInk] == 0);
        assert(SPRITE_PALETTE[colors.size()] == 0x5ca1);
#endif
        const auto firstPresentation = waits;
        onVBlank = [] {
            assert(!(REG_DISPCNT & DISPLAY_SPR_ACTIVE));
            CheckPage(0, 0x1111);
            CheckPage(1, 0x7777);
        };
        pixels.fill(1);
        macro_frontend::Present(pixels.data());
        CheckPageVisible(0, 0x1111);

        onVBlank = [] {
            CheckPageVisible(0, 0x1111);
            CheckPage(1, 0x2222);
        };
        pixels.fill(2);
        macro_frontend::Present(pixels.data());
        CheckPageVisible(1, 0x2222);

        onVBlank = [] {
            CheckPageVisible(1, 0x2222);
            CheckPage(0, 0x3333);
        };
        pixels.fill(3);
        macro_frontend::Present(pixels.data());
        CheckPageVisible(0, 0x3333);
        assert(waits == firstPresentation + 3);
        assert(std::all_of(VRAM_E + 12288, VRAM_E + 32768, [](u16 word) { return word == 0x7777; }));
        onVBlank = [] {
            if (VRAM_E_CR == (VRAM_ENABLE | VRAM_E_MAIN_SPRITE)) CheckPageVisible(0, 0x3333);
            else {
                CheckPage(0, 0x7777);
                CheckPage(1, 0x7777);
            }
        };
    }
    onVBlank = nullptr;
    assert(REG_DISPCNT == control && REG_MASTER_BRIGHT == brightness && REG_POWERCNT == route);
    assert(VRAM_E_CR == (VRAM_ENABLE | VRAM_E_LCD));
    assert(std::all_of(VRAM_E, VRAM_E + 32768, [](u16 word) { return word == 0x7777; }));
    assert(std::all_of(OAM, OAM + 512, [](u16 word) { return word == 0xa051; }));
    assert(std::all_of(SPRITE_PALETTE, SPRITE_PALETTE + 256, [](u16 word) { return word == 0x5ca1; }));
}

void Samples(u16 raw, unsigned count)
{
    held = raw;
    for (unsigned i = 0; i < count; ++i) macro_frontend::SampleQuitShortcut();
}

void CheckNativeQuitOff()
{
    globalIni = "[meta]\nformat_version=1\n[global]\nconfirm_quit=off\n";
    macro_frontend::LoadPreferences();
    assert(macro_frontend::RequestQuit());
    assert(macro_frontend::QuitAccepted() && busyChecks == 1 && waits == 0);
    assert(volume == std::vector<unsigned>{0});
    assert(!(REG_IE & IRQ_TIMER2));
}

void CheckNativeQuitCancel()
{
    globalIni = "[meta]\nformat_version=1\n[global]\nconfirm_quit=on\n";
    macro_frontend::LoadPreferences();
    held = KEY_TOUCH;
    answers = {{0, KEY_B, 0}};
    onVBlank = FeedVisiblePanels;
    assert(!macro_frontend::RequestQuit());
    assert(displayedPanels == 1 && busyChecks == 0 && !macro_frontend::QuitAccepted());
    assert(REG_IE & IRQ_TIMER2);
    assert((volume == std::vector<unsigned>{0, 127}));
    assert(VRAM_E_CR == (VRAM_ENABLE | VRAM_E_LCD));
}

void CheckSaveKeyBusy()
{
    macro_frontend::LoadPreferences();
    saveKeyBusy = true;
    answers = {{KEY_A, 0}};
    onVBlank = FeedVisiblePanels;
    assert(!macro_frontend::RequestQuit());
    assert(busyChecks == 1 && displayedPanels == 1);
    assert(REG_IE & IRQ_TIMER2);
    saveKeyBusy = false;
    assert(macro_frontend::RequestQuit());
    assert(busyChecks == 2 && displayedPanels == 1 && macro_frontend::QuitAccepted());
    assert(!(REG_IE & IRQ_TIMER2));
}

void CheckQuickMenuQuit()
{
    globalIni = "[meta]\nformat_version=1\n[global]\nconfirm_quit=on\n";
    macro_frontend::LoadPreferences();
    answers = {{0, KEY_UP, 0}, {KEY_A, 0}, {KEY_B, 0}, {KEY_A, 0}, {KEY_A, 0}};
    onVBlank = FeedVisiblePanels;
    assert(Input(Quick, true) == 0);
    assert(displayedPanels == 5 && busyChecks == 2 && macro_frontend::QuitAccepted());
    assert(volume == std::vector<unsigned>{0});
    assert(VRAM_E_CR == (VRAM_ENABLE | VRAM_E_LCD));
}

void CheckSnapshot(bool load, bool available)
{
    hasSave = available;
    if (!load && !available) saveKeyBusy = true;
    answers = {{0, KEY_DOWN, 0}};
    if (load) answers.push_back({KEY_DOWN, 0});
    answers.push_back(available ? std::vector<u16>{KEY_A, 0} : std::vector<u16>{KEY_A, 0, KEY_B, 0});
#ifdef TEST_SNAPSHOT_RESULT
    if (available) answers.push_back({0, static_cast<u16>(load ? KEY_B : KEY_A), 0});
#endif
    onVBlank = FeedVisiblePanels;
    assert(Input(Quick, true) == 0);
    assert(saves == static_cast<unsigned>(!load && available));
    assert(loads == static_cast<unsigned>(load && available));
#ifdef TEST_SNAPSHOT_RESULT
    assert(displayedPanels == answers.size());
#endif
    assert((volume == std::vector<unsigned>{0, 127}));
}

void CheckReset(bool accepted)
{
    answers = {{0, KEY_DOWN, 0}, {KEY_DOWN, 0}, {KEY_DOWN, 0}, {KEY_A, 0},
               {static_cast<u16>(accepted ? KEY_A : KEY_B), 0}};
    if (!accepted) answers.push_back({KEY_B, 0});
    onVBlank = FeedVisiblePanels;
    assert(Input(Quick, true) == 0);
    assert(resets == static_cast<unsigned>(accepted));
    assert((volume == std::vector<unsigned>{0, 127}));
}

std::vector<std::vector<u16>> NativePanelAnswers()
{
#if defined(TEST_OPTIONS_PAGE) && defined(TEST_GLOBAL_SETTINGS)
    return {{0, libmacro::key::X, 0}, {KEY_UP, 0}, {KEY_A, 0}};
#elif defined(TEST_OPTIONS_PAGE)
    return {{0, libmacro::key::X, 0}, {KEY_A, 0}};
#else
    return {{0, KEY_UP, 0}, {KEY_UP, 0}, {KEY_A, 0}};
#endif
}

void CheckActionReturn(bool reset, bool initiallyMuted)
{
    globalIni = "[meta]\nformat_version=1\n[global]\nmacro_mode=on\n";
    macro_frontend::LoadPreferences();
    macro_frontend::ShowGame();
    if (initiallyMuted) REG_IE &= ~IRQ_TIMER2;
    lateNativeInput = true;
    answers = reset ? std::vector<std::vector<u16>>{{0, KEY_DOWN, 0}, {KEY_DOWN, 0},
                                                   {KEY_DOWN, 0}, {KEY_A, 0}, {KEY_A, 0}}
                    : NativePanelAnswers();
    onVBlank = FeedVisiblePanels;
    assert(Input(Quick, true) == 0);
    assert(held == (KEY_A | KEY_TOUCH));
    assert((REG_IE & IRQ_TIMER2) == (initiallyMuted ? 0u : IRQ_TIMER2));
    assert(volume == (initiallyMuted ? std::vector<unsigned>{} : std::vector<unsigned>{0, 127}));
    assert(VRAM_E_CR == (VRAM_ENABLE | VRAM_E_LCD));
    assert(Input(KEY_A | KEY_TOUCH) == 0);
    Input(0);
    assert(Input(KEY_A) == KEY_A);
    Input(0);
    NativeSnapshotPoll(Input(Swap));
    assert(screenshots == 0);
}

void CheckSnapshotChord()
{
    for (int i = 0; i < 10; ++i) NativeSnapshotPoll(Swap);
    assert(screenshots == 0);
    // Native polling accumulates Y samples while either shoulder stays held.
    for (int i = 0; i < 4; ++i) {
        NativeSnapshotPoll(KEY_L | KEY_R | KEY_Y);
        NativeSnapshotPoll(KEY_L);
        NativeSnapshotPoll(Swap);
    }
    assert(screenshots == 0);
    NativeSnapshotPoll(KEY_L | KEY_R | KEY_Y);
    assert(screenshots == 1);
}

void CheckNativePanel()
{
    globalIni = "[meta]\nformat_version=1\n[global]\nmacro_mode=on\n";
    macro_frontend::LoadPreferences();
    macro_frontend::ShowGame();
    answers = NativePanelAnswers();
    onVBlank = FeedVisiblePanels;
    assert(Input(Quick, true) == 0);
    assert(nativePanels == 1 && REG_POWERCNT == MainTop);
    Input(0);
    assert(Input(Swap) == Swap && REG_POWERCNT == 0);
}

void CheckQuitHold(bool startup)
{
#ifdef TEST_SHORTCUT_BYPASS
    globalIni = "[meta]\nformat_version=1\n[global]\nconfirm_quit=on\n";
#endif
    macro_frontend::LoadPreferences();
    const auto dispatch = [startup](bool quits = false) {
        if (startup) return macro_frontend::ReadStartupInput();
        u16 keys = held;
        assert(macro_frontend::HandleGameplayInput(keys) == quits);
        return keys;
    };
    Samples(KEY_B, 1);
    assert(dispatch() == KEY_B);
    Samples(QuitKeys, 70);
    assert(dispatch() == 0);
    Samples(KEY_L | KEY_R, 1);
    assert(dispatch() == 0);
    Samples(Quick, 1);
    assert(dispatch() == KEY_SELECT); // Still-held quit shoulders cannot open Quick Menu.
    Samples(QuitKeys, 100);
    Samples(QuitKeys | KEY_LID, 1);
    Samples(QuitKeys, 120);
    for (int i = 0; i < 200; ++i) assert(dispatch() == 0);
    assert(!macro_frontend::QuitAccepted() && busyChecks == 0);
    Samples(QuitKeys, 1);
    assert(!macro_frontend::QuitAccepted() && waits == 0); // IRQ only latches the request.
    assert(dispatch(true) == 0);
    assert(macro_frontend::QuitAccepted() && busyChecks == 1);
}

#ifdef TEST_SHORTCUT_BYPASS
void CheckShortcutSaveKeyBusy()
{
    globalIni = "[meta]\nformat_version=1\n[global]\nconfirm_quit=on\n";
    macro_frontend::LoadPreferences();
    saveKeyBusy = true;
    answers = {{0, KEY_B, 0}};
    onVBlank = FeedVisiblePanels;
    Samples(QuitKeys, 121);
    assert(Input(QuitKeys, true) == 0);
    assert(!macro_frontend::QuitAccepted() && busyChecks == 1 && displayedPanels == 1);
    assert((REG_IE & IRQ_TIMER2) && (volume == std::vector<unsigned>{0, 127}));
    assert(VRAM_E_CR == (VRAM_ENABLE | VRAM_E_LCD));
    saveKeyBusy = false;
    Samples(0, 1);
    Samples(QuitKeys, 120);
    assert(Input(QuitKeys) == 0 && !macro_frontend::QuitAccepted());
    Samples(QuitKeys, 1);
    assert(Input(QuitKeys, true) == 0 && macro_frontend::QuitAccepted());
    assert(busyChecks == 2 && displayedPanels == 1 && !(REG_IE & IRQ_TIMER2));
}
#endif

void CheckSubmenuHold()
{
    macro_frontend::LoadPreferences();
    Samples(QuitKeys, 121);
    {
        const macro_frontend::SuspendQuitShortcut suspended;
        Samples(QuitKeys, 200);
    }
    Samples(QuitKeys, 200);
    assert(Input(QuitKeys) == 0 && !macro_frontend::QuitAccepted());
    Samples(0, 1);
    assert(Input(0) == 0);
    Samples(QuitKeys, 121);
    assert(Input(QuitKeys, true) == 0 && macro_frontend::QuitAccepted());
}

void CheckRouting()
{
    launcherIni = "[SRLOADER]\nMACRO_MODE=1\n";
    globalIni = "[meta]\nformat_version=1\n[global]\nmacro_mode=off\n";
    macro_frontend::LoadPreferences();
    macro_frontend::ShowGame();
    assert(REG_POWERCNT == MainTop && upperOffCalls == 0);
    macro_frontend::NativeSwapScreens();
    assert(REG_POWERCNT == 0);
    assert(Input(KEY_TOUCH) == KEY_TOUCH);
    macro_frontend::NativeSwapScreens();

    globalIni = "[meta]\nformat_version=1\n[global]\nmacro_mode=inherit\n";
    macro_frontend::LoadPreferences();
    assert(upperOffCalls == 1);
    macro_frontend::ShowGame();
    assert(REG_POWERCNT == 0);
    assert(Input(KEY_TOUCH) == 0);
    assert(Input(Swap | KEY_TOUCH) == Swap && REG_POWERCNT == MainTop);
    macro_frontend::NativeSwapScreens();
    assert(Input(Swap | KEY_TOUCH) == Swap && REG_POWERCNT == MainTop);
    assert(Input(KEY_TOUCH) == 0);
    Input(0);
    assert(Input(KEY_TOUCH) == KEY_TOUCH);
    assert(Input(Swap | KEY_TOUCH) == Swap && REG_POWERCNT == 0);
    assert(Input(KEY_TOUCH) == 0);
    macro_frontend::ShowControls();
    assert(REG_POWERCNT == MainTop && Input(KEY_TOUCH) == 0);
    Input(0);
    assert(Input(KEY_TOUCH) == KEY_TOUCH);
    assert(Input(KEY_L | KEY_R | KEY_Y) == (KEY_L | KEY_R | KEY_Y));
}
}

bool macro_frontend::SaveKeyBusy()
{
    ++busyChecks;
    return saveKeyBusy;
}

bool SaveStateAvailable(bool load)
{
    assert(VRAM_E_CR == (VRAM_ENABLE | VRAM_E_LCD));
    assert(!(REG_IE & IRQ_TIMER2));
    return !load || hasSave;
}
#ifdef TEST_SNAPSHOT_RESULT
bool SaveState() { assert(VRAM_E_CR == (VRAM_ENABLE | VRAM_E_LCD) && !(REG_IE & IRQ_TIMER2)); ++saves; return snapshotOk; }
bool LoadState() { assert(VRAM_E_CR == (VRAM_ENABLE | VRAM_E_LCD) && !(REG_IE & IRQ_TIMER2)); ++loads; return snapshotOk; }
#else
void SaveState() { assert(VRAM_E_CR == (VRAM_ENABLE | VRAM_E_LCD) && !(REG_IE & IRQ_TIMER2)); ++saves; }
void LoadState() { assert(VRAM_E_CR == (VRAM_ENABLE | VRAM_E_LCD) && !(REG_IE & IRQ_TIMER2)); ++loads; }
#endif
void macro_frontend::PressConsoleReset()
{
    assert(VRAM_E_CR == (VRAM_ENABLE | VRAM_E_LCD) && !(REG_IE & IRQ_TIMER2));
    ++resets;
    if (lateNativeInput) held = KEY_A | KEY_TOUCH;
}
void macro_frontend::ShowNativeControlPanel()
{
    assert(VRAM_E_CR == (VRAM_ENABLE | VRAM_E_LCD) && !(REG_IE & IRQ_TIMER2));
    ++nativePanels;
    if (lateNativeInput) held = KEY_A | KEY_TOUCH;
}

extern "C" FILE *__wrap_fopen(const char *path, const char *mode)
{
    assert(std::strcmp(mode, "r") == 0);
    const char *text = nullptr;
    if (std::strcmp(path, "/_nds/libmacro/settings.ini") == 0) text = globalIni;
    else if (std::strcmp(path, "/_nds/TWiLightMenu/settings.ini") == 0) text = launcherIni;
    else assert(std::strcmp(path, "/_nds/libmacro/settings.bak") == 0);
    if (!text) {
        errno = ENOENT;
        return nullptr;
    }
    FILE *file = std::tmpfile();
    assert(file);
    std::fputs(text, file);
    std::rewind(file);
    return file;
}

unsigned keysCurrent() { return held; }
void lcdSwap() { REG_POWERCNT ^= MainTop; }
void lcdMainOnBottom() { REG_POWERCNT &= ~MainTop; }
void lcdMainOnTop() { REG_POWERCNT |= MainTop; }
void powerOff(int bits) { assert(bits == PM_BACKLIGHT_TOP); ++upperOffCalls; }
void irqEnable(u32 bits) { REG_IE |= bits; }
void irqDisable(u32 bits) { REG_IE &= ~bits; }
void fifoSendValue32(unsigned channel, u32 message)
{
    assert(channel == FIFO_USER_01 && (message & ~0x7fu) == (SOUND_SET_VOLUME | (1u << 16)));
    volume.push_back(message & 0x7f);
}
bool dmaBusy(unsigned channel) { assert(channel == 3); return dmaPending; }
void vramSetBankE(u8 mode)
{
    assert(!dmaPending && !REG_DISPCAPCNT && !(REG_DISPCNT & DISPLAY_SPR_ACTIVE));
    VRAM_E_CR = VRAM_ENABLE | mode;
}
void swiWaitForVBlank()
{
    assert(++waits < 100);
    if (onVBlank) onVBlank();
    else if (touchDuringSwap) {
        held |= KEY_TOUCH;
        touchDuringSwap = false;
    } else if (dmaPending) dmaPending = false;
    else if (REG_DISPCAPCNT) REG_DISPCAPCNT = 0;
    else if (menuFrame < 3 && VRAM_E_CR == (VRAM_ENABLE | VRAM_E_MAIN_SPRITE) &&
             (REG_DISPCNT & DISPLAY_SPR_ACTIVE)) {
        assert(!(REG_IE & IRQ_TIMER2));
        assert(expectOverlayBottom == !(REG_POWERCNT & MainTop));
        assert((REG_DISPCNT & DISPLAY_SPRITE_ATTR_MASK) == DISPLAY_SPR_1D_LAYOUT);
        assert(VRAM_E[0] != 0x1eaf && OAM[24] == ATTR0_DISABLED && REG_MASTER_BRIGHT == 0);
        ++menuFrame;
        held = menuFrame == 2 ? dismiss : 0;
    } else if (injectLateInput && menuFrame == 3 && VRAM_E_CR == (VRAM_ENABLE | VRAM_E_LCD)) {
        held = KEY_B | KEY_TOUCH;
    }
}

int main(int argc, char **argv)
{
    assert(argc == 2);
    const std::string_view test = argv[1];
    if (test == "routing") CheckRouting();
    else if (test == "swap-touch") CheckSwapTouch();
    else if (test == "buffered-presentations") CheckBufferedPresentations();
    else if (test == "macro-resume") CheckMenu(true, false, KEY_A);
    else if (test == "macro-game-resume") CheckMenu(true, false, KEY_A, true);
    else if (test == "dual-back-muted") CheckMenu(false, true, KEY_B);
    else if (test == "dual-swapped-resume") CheckMenu(false, false, KEY_A, true);
    else if (test == "native-quit-off") CheckNativeQuitOff();
    else if (test == "native-quit-cancel") CheckNativeQuitCancel();
    else if (test == "savekey-busy-retry") CheckSaveKeyBusy();
    else if (test == "quick-menu-quit") CheckQuickMenuQuit();
    else if (test == "quit-hold") CheckQuitHold(false);
    else if (test == "startup-quit-hold") CheckQuitHold(true);
#ifdef TEST_SHORTCUT_BYPASS
    else if (test == "shortcut-savekey-busy") CheckShortcutSaveKeyBusy();
#endif
    else if (test == "submenu-hold") CheckSubmenuHold();
    else if (test == "native-save") CheckSnapshot(false, true);
    else if (test == "native-load") CheckSnapshot(true, true);
#ifdef TEST_SNAPSHOT_RESULT
    else if (test == "snapshot-save-result-error" || test == "snapshot-load-result-error") {
        snapshotOk = false;
        CheckSnapshot(test == "snapshot-load-result-error", true);
    }
#endif
    else if (test == "missing-save") CheckSnapshot(true, false);
    else if (test == "busy-save") CheckSnapshot(false, false);
    else if (test == "reset-confirm") CheckReset(true);
    else if (test == "reset-cancel") CheckReset(false);
    else if (test == "native-panel") CheckNativePanel();
    else if (test == "reset-audio-input") CheckActionReturn(true, false);
    else if (test == "panel-audio-input") CheckActionReturn(false, false);
    else if (test == "panel-muted-input") CheckActionReturn(false, true);
    else if (test == "snapshot-chord") CheckSnapshotChord();
    else if (test == "bank-conflict") {
        VRAM_E_CR = VRAM_ENABLE | VRAM_E_MAIN_SPRITE;
        assert(Input(Quick) == 0 && volume.empty());
        assert(Input(KEY_SELECT) == 0);
        Input(0);
        assert(Input(KEY_SELECT) == KEY_SELECT);
        assert(VRAM_E_CR == (VRAM_ENABLE | VRAM_E_MAIN_SPRITE));
    } else assert(false);
    std::printf("StellaDS adapter %s passed\n", argv[1]);
}
