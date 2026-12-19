// Test the renderer with multiple presentations while gameplay exposes only Resume.
#include "MacroFrontend.cpp"

#include <algorithm>
#include <array>
#include <cassert>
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
    std::fill_n(VRAM_E, 32768, 0x7777);
    std::fill_n(OAM, 512, 0xa051);
    std::fill_n(SPRITE_PALETTE, 256, 0x5ca1);
    const auto control = REG_DISPCNT;
    const auto brightness = REG_MASTER_BRIGHT;
    const auto route = REG_POWERCNT;
    std::array<std::uint8_t, libmacro::PanelWidth * libmacro::PanelHeight> pixels;
    {
        const macro_frontend::MainOverlay overlay;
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

extern "C" FILE *__wrap_fopen(const char *path, const char *mode)
{
    assert(std::strcmp(mode, "r") == 0);
    assert(std::strcmp(path, "/_nds/libmacro/settings.ini") == 0 ||
           std::strcmp(path, "/_nds/TWiLightMenu/settings.ini") == 0);
    const char *text = std::strstr(path, "libmacro") ? globalIni : launcherIni;
    if (!text) return nullptr;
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
