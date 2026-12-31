// SPDX-FileCopyrightText: 2026 Steffen Knauth
// SPDX-License-Identifier: MIT

#include <libmacro/hotkeys.h>
#include <libmacro/menu.h>

#include <cstring>

namespace libmacro {
namespace {

// Five-pixel uppercase glyphs, one bit per pixel in each row.
constexpr std::uint8_t Letters[][7] = {
    {14,17,17,31,17,17,17}, {30,17,17,30,17,17,30}, {14,17,16,16,16,17,14},
    {30,17,17,17,17,17,30}, {31,16,16,30,16,16,31}, {31,16,16,30,16,16,16},
    {14,17,16,23,17,17,15}, {17,17,17,31,17,17,17}, {14,4,4,4,4,4,14},
    {7,2,2,2,18,18,12}, {17,18,20,24,20,18,17}, {16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17}, {17,25,21,19,17,17,17}, {14,17,17,17,17,17,14},
    {30,17,17,30,16,16,16}, {14,17,17,17,21,18,13}, {30,17,17,30,20,18,17},
    {15,16,16,14,1,1,30}, {31,4,4,4,4,4,4}, {17,17,17,17,17,17,14},
    {17,17,17,17,17,10,4}, {17,17,17,21,21,27,17}, {17,17,10,4,10,17,17},
    {17,17,10,4,4,4,4}, {31,1,2,4,8,16,31},
};
constexpr std::uint8_t Digits[][7] = {
    {14,17,19,21,25,17,14}, {4,12,4,4,4,4,14}, {14,17,1,2,4,8,31},
    {30,1,1,14,1,1,30}, {2,6,10,18,31,2,2}, {31,16,16,30,1,1,30},
    {14,16,16,30,17,17,14}, {31,1,2,4,8,8,8}, {14,17,17,14,17,17,14},
    {14,17,17,15,1,1,14},
};
constexpr std::uint8_t Question[] = {14,17,1,2,4,0,4};
constexpr std::uint8_t Colon[] = {0,4,4,0,4,4,0};
constexpr std::uint8_t Blank[] = {0,0,0,0,0,0,0};
constexpr const char *Labels[] = {"RESUME", "SAVE STATE", "LOAD STATE", "RESET", "GLOBAL SETTINGS",
                                  "EMULATOR MENU", "QUIT"};
constexpr int ActionCount = sizeof(Labels) / sizeof(*Labels);
using namespace panel;

Color RowInk(bool focused, bool available = true)
{
    if (focused) return available ? SelectedInk : SelectedMuted;
    return available ? Ink : Muted;
}
std::uint8_t pixels[PanelWidth * PanelHeight];

const std::uint8_t *Glyph(char c)
{
    if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
    if (c >= 'A' && c <= 'Z') return Letters[c - 'A'];
    if (c >= '0' && c <= '9') return Digits[c - '0'];
    if (c == '?') return Question;
    if (c == ':') return Colon;
    return Blank;
}

void Rect(int x, int y, int width, int height, std::uint8_t color)
{
    for (int row = y; row < y + height; ++row)
        std::memset(pixels + row * PanelWidth + x, color, width);
}

void Text(int x, int y, const char *text, std::uint8_t color)
{
    for (; *text && x + 5 <= PanelWidth - 8; ++text, x += 6) {
        const auto *glyph = Glyph(*text);
        for (int row = 0; row < 7; ++row)
            for (int column = 0; column < 5; ++column)
                if (glyph[row] & (16 >> column)) pixels[(y + row) * PanelWidth + x + column] = color;
    }
}

void Panel(int top, int height, const char *title)
{
    std::memset(pixels, 0, sizeof(pixels));
    Rect(0, top, PanelWidth, height, Border);
    Rect(2, top + 2, PanelWidth - 4, height - 4, Background);
    Text(10, top + 10, title, Ink);
    Rect(10, top + 22, PanelWidth - 20, 1, Border);
}

void Release(const MenuUi &ui)
{
    while (ui.held() & ~key::Lid) ui.waitFrame();
}

std::uint32_t ReadNavigation(const MenuUi &ui, std::uint32_t extra = 0)
{
    Release(ui);
    std::uint32_t pressed;
    do {
        ui.waitFrame();
        pressed = ui.held() & (key::A | key::B | key::Up | key::Down | extra);
    } while (!pressed);
    return pressed;
}

void SettingsError(const MenuUi &ui, SettingsResult result)
{
    if (result == SettingsResult::Unsupported)
        RunDialog(ui, "SETTINGS NOT CHANGED", "UNSUPPORTED SETTINGS FILE", false);
    else
        RunDialog(ui, "SETTINGS STORAGE ERROR", "CHECK STORAGE AND RETRY", false);
}

[[gnu::noinline]] void RunGlobalSettings(const MenuUi &ui)
{
    GlobalSettings original;
    const auto loaded = ReadGlobalSettings(original);
    if (loaded != SettingsResult::Ok) {
        SettingsError(ui, loaded);
        return;
    }

    auto draft = original;
    int selected = 0;
    for (;;) {
        const bool changed = draft.macroMode != original.macroMode || draft.confirmQuit != original.confirmQuit ||
                             draft.theme != original.theme;
        constexpr int ValueX = 99;
        Panel(0, PanelHeight, "GLOBAL SETTINGS");
        Rect(7, 28 + selected * 15, PanelWidth - 14, 13, Selection);
        Text(12, 31, "MACRO MODE:", RowInk(selected == 0));
        const char *mode = "INHERIT";
        if (draft.macroMode == MacroOverride::On) mode = "ON";
        if (draft.macroMode == MacroOverride::Off) mode = "OFF";
        Text(ValueX, 31, mode, RowInk(selected == 0));
        Text(12, 46, "CONFIRM QUIT:", RowInk(selected == 1));
        Text(ValueX, 46, draft.confirmQuit ? "ON" : "OFF", RowInk(selected == 1));
        Text(12, 61, "COLOR THEME:", RowInk(selected == 2));
        Text(ValueX, 61, ThemeLabel(draft.theme), RowInk(selected == 2));
        Text(12, 76, "SAVE CHANGES", RowInk(selected == 3, changed));
        Text(10, 91, draft.macroMode == MacroOverride::Off ? "OFF EXPECTS TWO SCREENS" :
                                                          "INHERIT USES TWILIGHT DEFAULT", Ink);
        Text(10, 102, "APPLIES AFTER RELAUNCH", Ink);
        Text(10, 113, "A: SELECT   B: CANCEL", Ink);
        ui.present(pixels);

        const auto pressed = ReadNavigation(ui);
        if (pressed & key::B) {
            Release(ui);
            return;
        }
        if (pressed & key::Up) selected = (selected + 3) % 4;
        else if (pressed & key::Down) selected = (selected + 1) % 4;
        else if (selected == 0) {
            draft.macroMode = draft.macroMode == MacroOverride::Inherit ? MacroOverride::On :
                              draft.macroMode == MacroOverride::On ? MacroOverride::Off : MacroOverride::Inherit;
        } else if (selected == 1) {
            draft.confirmQuit = !draft.confirmQuit;
        } else if (selected == 2) {
            draft.theme = NextTheme(draft.theme);
        } else if (changed) {
            Release(ui);
            const auto saved = ui.saveSettings(draft);
            if (saved == SettingsResult::Ok) {
                RunDialog(ui, "GLOBAL SETTINGS SAVED", "APPLIES AFTER RELAUNCH", false);
                return;
            }
            SettingsError(ui, saved);
        }
    }
}

}

Action RunQuickMenu(const MenuUi &ui, MenuActions actions, Action initial)
{
    struct Page {
        Action items[ActionCount];
        int count = 0;
        int selected = 0;
    } primary, options;
    actions.supported |= ActionBit(Action::Resume);
    actions.available |= ActionBit(Action::Resume);
    for (int index = 0; index < ActionCount; ++index) {
        const auto action = static_cast<Action>(index);
        if (!(actions.supported & ActionBit(action))) continue;
        auto &page = action == Action::GlobalSettings || action == Action::EmulatorMenu ? options : primary;
        if (&page == &primary && action == initial) page.selected = page.count;
        page.items[page.count++] = action;
    }

    bool inOptions = false;
    int presentedSelection = -1;
    for (;;) {
        auto &page = inOptions ? options : primary;
        if (page.selected != presentedSelection) {
            Panel(0, PanelHeight, inOptions ? "OPTIONS" : "QUICK MENU");
            for (int index = 0; index < page.count; ++index) {
                const int y = 28 + index * 12;
                if (index == page.selected) Rect(7, y, PanelWidth - 14, 11, Selection);
                const auto action = page.items[index];
                Text(12, y + 2, Labels[static_cast<unsigned>(action)],
                     RowInk(index == page.selected, actions.available & ActionBit(action)));
            }
            if (!page.count) Text(12, 30, "NO OPTIONS AVAILABLE", Muted);
            Text(10, 112, inOptions ? "A:SELECT  B:BACK" : "A:SELECT  B:RESUME  X:OPTIONS", Ink);
            ui.present(pixels);
            presentedSelection = page.selected;
        }
        const auto pressed = ReadNavigation(ui, inOptions ? 0 : key::X);

        if (pressed & key::B) {
            if (!inOptions) {
                Release(ui);
                return Action::Resume;
            }
            inOptions = false;
            presentedSelection = -1;
        } else if (pressed & key::X) {
            inOptions = true;
            options.selected = 0;
            presentedSelection = -1;
        } else if (page.count) {
            if (pressed & key::Up) page.selected = (page.selected + page.count - 1) % page.count;
            else if (pressed & key::Down) page.selected = (page.selected + 1) % page.count;
            else if (actions.available & ActionBit(page.items[page.selected])) {
                Release(ui);
                if (page.items[page.selected] == Action::GlobalSettings) {
                    RunGlobalSettings(ui);
                    presentedSelection = -1;
                } else {
                    return page.items[page.selected];
                }
            }
        }
    }
}

bool RunDialog(const MenuUi &ui, const char *title, const char *detail, bool confirmation,
               const char *confirmControls)
{
    constexpr int Top = 30;
    Panel(Top, 68, title);
    Text(10, Top + 32, detail, Ink);
    Text(10, Top + 50, confirmation ? confirmControls : "A OR B: RETURN", Ink);
    ui.present(pixels);
    Release(ui);

    std::uint32_t buttons;
    do {
        ui.waitFrame();
        buttons = ui.held() & (key::A | key::B);
    } while (!buttons);
    Release(ui);
    return buttons == key::A;
}

}
