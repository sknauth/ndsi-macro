#include <cassert>
#include <cstdint>
#include <cstdio>

#ifdef GIMLIDS_LIBMACRO
#include <libmacro/input.h>
#endif

using u32 = std::uint32_t;
constexpr u32 KEY_A = 1u << 0;
constexpr u32 KEY_START = 1u << 3;
constexpr u32 KEY_R = 1u << 8;
constexpr u32 KEY_L = 1u << 9;
constexpr u32 KEY_TOUCH = 1u << 12;

struct Snapshot {
    u32 dispatched;
    bool switched;
};
static u32 prior;
#ifdef GIMLIDS_LIBMACRO
static libmacro::DisplayShortcut filter(KEY_L, KEY_START, KEY_TOUCH);
#else
static u32 blockedMacroKeys;
static u32 pressed;
u32 keysDown()
{
    return pressed;
}
#endif

Snapshot sample(u32 keys)
{
#ifdef GIMLIDS_LIBMACRO
    const auto input = filter.Filter(keys, keys & ~prior);
    prior = keys;
    return {input.keys, input.toggleView};
#else
    pressed = keys & ~prior;
    prior = keys;
#include "macro_input_filter.inc"
            return {keys, true};
        }
    return {keys, false};
#endif
}

void expect(u32 held, u32 dispatched, bool switched = false)
{
    const Snapshot result = sample(held);
    assert(result.dispatched == dispatched && result.switched == switched);
}

void reset(u32 blocked = 0)
{
#ifdef GIMLIDS_LIBMACRO
    filter = libmacro::DisplayShortcut(KEY_L, KEY_START, KEY_TOUCH);
    filter.BlockUntilReleased(blocked);
#else
    blockedMacroKeys = blocked;
#endif
    prior = 0;
}

int main()
{
    constexpr u32 chord = KEY_L | KEY_START;

    // START alone retains native dispatch.
    expect(KEY_START, KEY_START);
    expect(KEY_START, KEY_START);
    expect(0, 0);

    // Repeated START taps switch views. Releasing L first keeps START blocked.
    reset();
    expect(KEY_L, KEY_L);
    expect(chord, 0, true);
    expect(chord, KEY_L);
    expect(KEY_L, KEY_L);
    expect(chord, 0, true);
    expect(KEY_START, 0);
    expect(0, 0);
    expect(KEY_START, KEY_START);

    // An extra button prevents switching, while the chord still consumes START.
    reset();
    expect(chord | KEY_A, KEY_L | KEY_A);
    expect(chord, KEY_L);
    expect(KEY_START, 0);
    expect(0, 0);
    expect(KEY_START, KEY_START);

    // A held stylus stays blocked across both switches.
    reset();
    expect(KEY_TOUCH, KEY_TOUCH);
    expect(chord | KEY_TOUCH, 0, true);
    expect(KEY_L | KEY_TOUCH, KEY_L);
    expect(chord | KEY_TOUCH, 0, true);
    expect(0, 0);

    // Simulate keys blocked on menu return. Fresh presses restore L+R dispatch.
    reset(KEY_L | KEY_START);
    expect(chord, 0);
    expect(KEY_L, 0);
    expect(chord, 0, true);
    expect(KEY_L, 0);
    expect(KEY_L | KEY_R, KEY_R);
    expect(KEY_R, KEY_R);
    expect(KEY_L | KEY_R, KEY_L | KEY_R);

    std::puts("Five hotkey input sequences passed");
}
