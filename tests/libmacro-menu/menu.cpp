#include <libmacro/hotkeys.h>
#include <libmacro/menu.h>

#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>
#include <deque>
#include <vector>

using namespace libmacro;

namespace {
using Panel = std::array<std::uint8_t, PanelWidth * PanelHeight>;
std::deque<std::uint32_t> input;
std::uint32_t held = 0;
std::vector<Panel> frames;

std::uint32_t Held() { return held; }
void Wait()
{
    assert(!input.empty());
    held = input.front();
    input.pop_front();
}
void Present(const std::uint8_t *pixels)
{
    frames.emplace_back();
    std::copy_n(pixels, PanelWidth * PanelHeight, frames.back().begin());
}
const MenuUi ui{Held, Wait, Present};

std::uint8_t Pixel(const Panel &panel, int x, int y) { return panel[y * PanelWidth + x]; }
}

int main()
{
    static_assert(key::QuickMenuPressed(key::QuickMenu, key::Select));
    static_assert(key::QuickMenuPressed(key::QuickMenu | key::Touch, key::QuickMenu));
    static_assert(!key::QuickMenuPressed(key::QuickMenu, key::L | key::R));
    static_assert(!key::QuickMenuPressed(key::L | key::R, key::L | key::R));
    static_assert(!key::QuickMenuPressed(key::Select, key::Select));
    static_assert(!key::QuickMenuPressed(key::QuickMenu | key::Start, key::Select));
    static_assert(!key::QuickMenuPressed(key::QuickMenu | key::Lid, key::Select));
    static_assert(!key::QuickMenuPressed(key::Quit, key::B));
    std::puts("PASS Quick Menu chord precedence and edge");

    const unsigned save = ActionBit(Action::SaveState);
    const unsigned quit = ActionBit(Action::Quit);
    held = key::QuickMenu | key::A;
    input = {key::A, 0, key::Down, 0, key::A, key::A | key::B, 0, key::Down, 0, key::A, 0};
    assert(RunQuickMenu(ui, {save | quit, quit}, Action::Resume) == Action::Quit);
    assert(input.empty() && frames.size() == 3);
    assert(Pixel(frames[0], 7, 28) == 3);
    assert(Pixel(frames[1], 7, 40) == 3);
    assert(Pixel(frames[2], 7, 52) == 3);
    assert(Pixel(frames[2], 7, 64) == 1);  // Unsupported actions consume no rows.
#if __has_include(<libmacro/theme.h>)
    assert(Pixel(frames[0], 12, 30) == panel::SelectedInk);
    assert(Pixel(frames[1], 13, 42) == panel::SelectedMuted);
#endif
    std::puts("PASS capability and availability filtering");

    frames.clear();
    input = {key::Up, 0, key::A | key::B, 0};
    assert(RunQuickMenu(ui, {quit, quit}, Action::Resume) == Action::Resume);
    assert(input.empty() && frames.size() == 2 && Pixel(frames[1], 7, 40) == 3);
    frames.clear();
    input = {key::Up, key::Up | key::B, 0, key::Down, key::Down, 0, key::A, key::A, 0};
    assert(RunQuickMenu(ui, {0, 0}, Action::Quit) == Action::Resume);
    assert(input.empty() && frames.size() == 1);
    std::puts("PASS wrap, cancel and mandatory Resume");

#ifdef TEST_OPTIONS_PAGE
    const unsigned settings = ActionBit(Action::GlobalSettings);
    const unsigned emulator = ActionBit(Action::EmulatorMenu);
    const unsigned reset = ActionBit(Action::Reset);
    const unsigned load = ActionBit(Action::LoadState);
    const MenuActions all{save | load | reset | quit | settings | emulator, reset | quit | emulator};
    frames.clear();
    input = {key::X | key::A, key::X | key::A, 0, key::A, 0, key::B, key::B | key::A, 0, key::A, 0};
    assert(RunQuickMenu(ui, all, Action::Reset) == Action::Reset);
    assert(input.empty() && frames.size() == 3 && frames[0] == frames[2]);
    assert(Pixel(frames[0], 7, 64) == 3 && Pixel(frames[0], 7, 88) == 1);
    assert(Pixel(frames[0], 130, 112) == 2); // First lit pixel of X:OPTIONS.
    assert(Pixel(frames[1], 7, 28) == 3 && Pixel(frames[1], 7, 52) == 1);
    std::puts("PASS Options hotkey, disabled Settings, Back and primary focus");

    frames.clear();
    input = {key::X, 0, key::X, 0, key::Down, 0, key::A, 0};
    assert(RunQuickMenu(ui, all, Action::Resume) == Action::EmulatorMenu);
    assert(input.empty() && frames.size() == 3 && Pixel(frames[2], 7, 40) == 3);

    frames.clear();
    input = {key::X, 0, key::Up, 0, key::A, 0, key::B, 0, key::B, 0};
    assert(RunQuickMenu(ui, {0, 0}, Action::Resume) == Action::Resume);
    assert(input.empty() && frames.size() == 3 && Pixel(frames[1], 7, 28) == 1);
    std::puts("PASS Options native handoff and empty capability page");
#endif

    frames.clear();
    held = key::A;
    input = {key::A, 0, key::A | key::B, 0};
    assert(!RunDialog(ui, "QUIT GIMLIDS?", "", true));
    assert(input.empty() && frames.size() == 1);
    const auto &panel = frames.front();
    assert(Pixel(panel, 0, 0) == 0 && Pixel(panel, 0, 30) == 5);
    assert(Pixel(panel, 10, 40) == 1 && Pixel(panel, 11, 40) == 2 && Pixel(panel, 10, 41) == 2);
    input = {key::A, 0};
    assert(RunDialog(ui, "QUIT GIMLIDS?", "", true));
    assert(input.empty() && frames.size() == 2 && frames[0] == frames[1]);
    std::puts("PASS dialog release gate and standalone title pixels");
#ifdef TEST_DISMISS_DIALOG
    frames.clear();
    for (auto answer : {key::A, key::B, key::A | key::B}) {
        held = key::B;
        input = {key::B, 0, answer, 0};
        assert(!RunDialog(ui, "QUIT STOPPED", "WRITE FAILED", false));
        assert(input.empty() && held == 0);
    }
    assert(frames.size() == 3 && frames[0] == frames[1] && frames[1] == frames[2]);
    assert(Pixel(frames[0], 95, 80) == 2); // Final S in DISMISS, beyond the old RETURN footer.
    std::puts("PASS informational dialog dismisses identically with A, B or both");
#endif
}
