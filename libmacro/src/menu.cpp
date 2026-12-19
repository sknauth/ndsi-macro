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
constexpr const char *Labels[] = {"RESUME", "SAVE STATE", "LOAD STATE", "RESET", "EMULATOR MENU", "QUIT"};
constexpr int ActionCount = sizeof(Labels) / sizeof(*Labels);
constexpr std::uint8_t Background = 1, Ink = 2, Selection = 3, Muted = 4, Border = 5;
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

}

Action RunQuickMenu(const MenuUi &ui, MenuActions actions, Action initial)
{
    Action items[ActionCount];
    int count = 0;
    int selected = 0;
    actions.supported |= ActionBit(Action::Resume);
    actions.available |= ActionBit(Action::Resume);
    for (int index = 0; index < ActionCount; ++index) {
        const auto action = static_cast<Action>(index);
        if (!(actions.supported & ActionBit(action))) continue;
        if (action == initial) selected = count;
        items[count++] = action;
    }

    int presentedSelection = -1;
    for (;;) {
        if (selected != presentedSelection) {
            Panel(0, PanelHeight, "QUICK MENU");
            for (int index = 0; index < count; ++index) {
                const int y = 28 + index * 12;
                if (index == selected) Rect(7, y, PanelWidth - 14, 11, Selection);
                const auto action = items[index];
                Text(12, y + 2, Labels[static_cast<unsigned>(action)],
                     (actions.available & ActionBit(action)) ? Ink : Muted);
            }
            Text(10, 112, "A: SELECT   B: RESUME", Ink);
            ui.present(pixels);
            presentedSelection = selected;
        }
        Release(ui);

        std::uint32_t pressed;
        do {
            ui.waitFrame();
            pressed = ui.held() & (key::A | key::B | key::Up | key::Down);
        } while (!pressed);

        if (pressed & key::B) {
            Release(ui);
            return Action::Resume;
        }
        if (pressed & key::Up) selected = (selected + count - 1) % count;
        else if (pressed & key::Down) selected = (selected + 1) % count;
        else if (actions.available & ActionBit(items[selected])) {
            Release(ui);
            return items[selected];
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
