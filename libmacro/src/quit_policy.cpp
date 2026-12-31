// SPDX-FileCopyrightText: 2026 Steffen Knauth
// SPDX-License-Identifier: MIT

#include <libmacro/quit.h>

namespace libmacro {

void Quit::Sample(std::uint32_t held)
{
    if (active || (held & (chord | suspend)) != chord) samples = 0;
    else if (samples <= holdIntervals && ++samples == holdIntervals + 1) pending = true;
}

void Quit::ResetShortcut(std::uint32_t held)
{
    pending = false;
    samples = (held & chord) == chord ? holdIntervals + 1 : 0;
}

std::uint32_t Quit::Filter(std::uint32_t held)
{
    // Keep the remaining parts of the complete chord blocked until release.
    blocked &= held;
    if ((held & chord) == chord) blocked |= chord;
    return accepted ? 0 : held & ~blocked;
}

void Quit::Request(bool confirm, const QuitActions &actions, QuitOrigin origin)
{
    active = true;
    pending = false;
    const bool restoreRunning = !actions.isPaused(actions.context);
    if (restoreRunning) actions.setPaused(actions.context, true);

    if (origin == QuitOrigin::HeldShortcut || !confirm || actions.confirm()) {
        const char *error = actions.flushPendingWrites(actions.context);
        if (error) actions.showError(error);
        else accepted = true;
    }

    if (!accepted && restoreRunning) actions.setPaused(actions.context, false);
    active = false;
}

}
