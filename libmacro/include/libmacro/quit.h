// SPDX-FileCopyrightText: 2026 Steffen Knauth
// SPDX-License-Identifier: MIT

#ifndef LIBMACRO_QUIT_H
#define LIBMACRO_QUIT_H

#include <cstdint>

namespace libmacro {

enum class QuitOrigin { Menu, HeldShortcut };

struct QuitActions {
    void *context;
    bool (*isPaused)(void *);
    void (*setPaused)(void *, bool);
    bool (*confirm)();
    // Return a message when shutdown is blocked, or nullptr when ready.
    const char *(*flushPendingWrites)(void *);
    void (*showError)(const char *);
};

class Quit {
public:
    constexpr Quit(std::uint32_t chord, std::uint32_t suspend, unsigned holdIntervals)
        : chord(chord), suspend(suspend), holdIntervals(holdIntervals) {}

    // Sample exactly once per display interval, including during native menus.
    // This is the only method called from the display IRQ.
    void Sample(std::uint32_t held);

    // Call while sampling is suspended. Discard a pending request and require
    // an already-held chord to be interrupted before it can request quit again.
    void ResetShortcut(std::uint32_t held);

    bool Pending() const { return pending && !accepted; }
    std::uint32_t Filter(std::uint32_t held);
    // Pass HeldShortcut only when servicing a completed hold in the foreground.
    void Request(bool confirm, const QuitActions &actions, QuitOrigin origin = QuitOrigin::Menu);
    bool Accepted() const { return accepted; }

private:
    std::uint32_t chord;
    std::uint32_t suspend;
    unsigned holdIntervals;
    unsigned samples = 0;
    volatile bool pending = false;
    volatile bool active = false;
    std::uint32_t blocked = 0;
    bool accepted = false;
};

}

#endif
