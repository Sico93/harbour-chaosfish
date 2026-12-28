// SPDX-License-Identifier: GPL-3.0-or-later
#include "progress.h"

Progress::State Progress::state(const ProgressEntry &e)
{
    if (e.watchedAt > 0)
        return Watched;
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

qint64 Progress::resumePosition(const ProgressEntry &e)
{
    if (state(e) != InProgress)
        return 0;
    return qMax<qint64>(0, e.positionMs - ResumeBackMs);
}

double Progress::fraction(const ProgressEntry &e)
{
    if (e.watchedAt > 0)
        return 1.0;
    if (e.durationMs <= 0)
        return 0.0;
    return qBound(0.0, double(e.positionMs) / double(e.durationMs), 1.0);
}

int Progress::remainingMinutes(const ProgressEntry &e)
{
    if (e.watchedAt > 0 || e.durationMs <= 0)
        return 0;
    const qint64 rest = qMax<qint64>(0, e.durationMs - e.positionMs);
    return int((rest + 59999) / 60000);
}
