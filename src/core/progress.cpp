// SPDX-License-Identifier: GPL-3.0-or-later
#include "progress.h"

namespace {
// Stelle liegt am Ende (Schwelle erreicht bzw. Dauer unbekannt): gilt nicht als angefangen
bool atEnd(const ProgressEntry &e, double thresholdPercent)
{
    return e.durationMs > 0 && e.positionMs * 100.0 >= e.durationMs * thresholdPercent;
}
}

Progress::State Progress::state(const ProgressEntry &e, double thresholdPercent)
{
    const bool started = e.positionMs >= StartedAfterMs && !atEnd(e, thresholdPercent);
    if (e.watchedAt > 0)
        return started ? InProgress : Watched;   // erneutes Ansehen
    if (e.positionMs >= StartedAfterMs)
        return InProgress;
    return Unwatched;
}

ProgressEntry Progress::update(const ProgressEntry &e, qint64 positionMs, qint64 durationMs, qint64 now,
                               double thresholdPercent)
{
    ProgressEntry n = e;
    n.positionMs = qMax<qint64>(0, positionMs);
    if (durationMs > 0)
        n.durationMs = durationMs;
    n.lastWatchedAt = now;
    if (n.watchedAt == 0 && n.durationMs > 0 && n.positionMs * 100.0 >= n.durationMs * thresholdPercent)
        n.watchedAt = now;
    return n;
}

qint64 Progress::resumePosition(const ProgressEntry &e, double thresholdPercent)
{
    if (state(e, thresholdPercent) != InProgress)
        return 0;
    return qMax<qint64>(0, e.positionMs - ResumeBackMs);
}

double Progress::fraction(const ProgressEntry &e, double thresholdPercent)
{
    if (state(e, thresholdPercent) == Watched)
        return 1.0;
    if (e.durationMs <= 0)
        return 0.0;
    return qBound(0.0, double(e.positionMs) / double(e.durationMs), 1.0);
}

int Progress::remainingMinutes(const ProgressEntry &e, double thresholdPercent)
{
    if (state(e, thresholdPercent) == Watched || e.durationMs <= 0)
        return 0;
    const qint64 rest = qMax<qint64>(0, e.durationMs - e.positionMs);
    return int((rest + 59999) / 60000);
}
