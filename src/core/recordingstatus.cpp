// SPDX-License-Identifier: GPL-3.0-or-later
#include "recordingstatus.h"
#include "schedule.h"

namespace RecordingStatus {

Status compute(const Session &session, const Room *room, bool hasRecording)
{
    if (hasRecording)
        return Yes;
    if (session.doNotRecord)
        return No;
    if (room) {
        const QString &r = room->recording;
        if (r == QLatin1String("RECORDING_FORBIDDEN") || r == QLatin1String("RECORDING_NOT_POSSIBLE")
            || r == QLatin1String("NOT_RECORDED_BY_DEFAULT"))
            return No;
        if (r == QLatin1String("RECORD_BY_DEFAULT"))
            return Yes;
        return Unknown;
    }
    if (session.roomGuid.isEmpty())
        return No;
    return Unknown;
}

bool visibleIn(Mode mode, Status status, bool hideUnknownInRemote)
{
    switch (mode) {
    case Remote:
        return status == Yes || (status == Unknown && !hideUnknownInRemote);
    case OnEvent:
        return status != Yes;
    case All:
        break;
    }
    return true;
}

QString statusName(Status status)
{
    switch (status) {
    case Yes:
        return QStringLiteral("YES");
    case No:
        return QStringLiteral("NO");
    case Unknown:
        break;
    }
    return QStringLiteral("UNKNOWN");
}

QString modeName(Mode mode)
{
    switch (mode) {
    case Remote:
        return QStringLiteral("remote");
    case OnEvent:
        return QStringLiteral("on_event");
    case All:
        break;
    }
    return QStringLiteral("all");
}

Mode modeFromString(const QString &s, Mode fallback)
{
    if (s == QLatin1String("all"))
        return All;
    if (s == QLatin1String("remote"))
        return Remote;
    if (s == QLatin1String("on_event"))
        return OnEvent;
    return fallback;
}

} // namespace RecordingStatus
