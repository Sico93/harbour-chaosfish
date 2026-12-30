// SPDX-License-Identifier: GPL-3.0-or-later
#include "notices.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QLocale>
#include <QStringList>

namespace {

QString roomName(const Schedule &schedule, const QString &guid)
{
    const Room *room = schedule.roomByGuid(guid);
    return room ? room->name : QString();
}

QString timeText(qint64 utc, qint64 reference, const QTimeZone &zone)
{
    const QDateTime t = QDateTime::fromMSecsSinceEpoch(utc * 1000, zone);
    const QDateTime r = QDateTime::fromMSecsSinceEpoch(reference * 1000, zone);
    // Anderer Tag: Wochentag dazu, sonst ist „18:30“ missverständlich.
    if (t.date() != r.date())
        return QLocale().toString(t, QStringLiteral("ddd HH:mm"));
    return t.toString(QStringLiteral("HH:mm"));
}

bool isMoved(const QString &title)
{
    return title.contains(QLatin1String("(moved event)"), Qt::CaseInsensitive);
}

SeenState snapshot(const Session &s, const SeenState &old)
{
    SeenState n = old;
    n.title = s.title;
    n.roomGuid = s.roomGuid;
    n.startUtc = s.startUtc;
    n.state = s.state;
    n.missingCount = 0;
    return n;
}

} // namespace

ChangeDetector::Result ChangeDetector::compare(const QString &guid, const Session *session, const SeenState &seen,
                                               const Schedule &schedule, RecordingStatus::Mode mode, qint64 now,
                                               const QTimeZone &zone)
{
    Result r;
    r.notice.kind = Notice::Change;
    r.notice.guid = guid;

    // Eingelesen, ohne im Fahrplan zu stehen (ADR-015): nie melden. Taucht die Session auf,
    // gilt still der Stand aus dem Fahrplan.
    const bool imported = seen.state == QLatin1String("IMPORTED");
    if (!session || session->state == QLatin1String("DELETED")) {
        r.next = seen;
        if (seen.state == QLatin1String("REMOVED") || imported)
            return r;
        // Erst nach zwei Abrufen ohne die guid: einzelne fehlerhafte Abrufe kommen vor.
        r.next.missingCount = seen.missingCount + 1;
        if (r.next.missingCount < 2 && !(session && session->state == QLatin1String("DELETED")))
            return r;
        r.next.state = QStringLiteral("REMOVED");
        const bool past = seen.startUtc >= 0 && seen.startUtc < now;
        if (!past && !seen.title.isEmpty()) {
            r.hasNotice = true;
            r.notice.summary = QCoreApplication::translate("Notices", "No longer in the schedule");
            r.notice.body = seen.title;
            r.notice.startUtc = seen.startUtc;
        }
        return r;
    }

    const Session &s = *session;
    r.next = snapshot(s, seen);
    r.notice.roomGuid = s.roomGuid;
    r.notice.startUtc = s.startUtc;

    // Noch kein Vergleichsstand: still anlegen, sonst kämen beim ersten Start falsche Meldungen.
    if ((seen.startUtc < 0 && seen.title.isEmpty()) || imported)
        return r;
    // Vergangene Sessions: nichts mehr melden (ADR-008).
    const qint64 end = s.endUtc > s.startUtc ? s.endUtc : s.startUtc;
    if (end >= 0 && end < now)
        return r;

    QStringList lines;
    if (s.state == QLatin1String("CANCELED") && seen.state != QLatin1String("CANCELED")) {
        r.hasNotice = true;
        r.notice.summary = QCoreApplication::translate("Notices", "Cancelled: %1").arg(s.title);
    }
    if (isMoved(s.title) && !isMoved(seen.title)) {
        const Session *target = schedule.sessionBySlug(s.movedToSlug);
        if (target && target->guid != guid) {
            lines << QCoreApplication::translate("Notices", "Re-created: %1, %2").arg(target->title, timeText(target->startUtc, -1, zone));
            r.notice.targetGuid = target->guid;
        } else {
            lines << QCoreApplication::translate("Notices", "Re-created, details in the description");
        }
        if (!r.hasNotice)
            r.notice.summary = QCoreApplication::translate("Notices", "Moved: %1").arg(seen.title);
        r.hasNotice = true;
    }
    if (seen.startUtc >= 0 && s.startUtc >= 0 && qAbs(s.startUtc - seen.startUtc) >= 5 * 60) {
        lines << QCoreApplication::translate("Notices", "New time: %1 → %2").arg(timeText(seen.startUtc, s.startUtc, zone),
                                               timeText(s.startUtc, seen.startUtc, zone));
        r.hasNotice = true;
    } else if (s.state == QLatin1String("DELAYED") && seen.state != QLatin1String("DELAYED")) {
        lines << QCoreApplication::translate("Notices", "Delayed");
        r.hasNotice = true;
    }
    // Raum nur im Modus On Event (Nano, 28.12.2026); der Vergleichsstand wird trotzdem fortgeschrieben.
    if (mode == RecordingStatus::OnEvent && s.roomGuid != seen.roomGuid && !s.roomGuid.isEmpty()) {
        const QString now_ = roomName(schedule, s.roomGuid);
        if (seen.roomGuid.isEmpty()) {
            lines << QCoreApplication::translate("Notices", "Room: %1").arg(now_);
        } else {
            const QString before = roomName(schedule, seen.roomGuid);
            lines << QCoreApplication::translate("Notices", "New room: %1 → %2").arg(before.isEmpty() ? QCoreApplication::translate("Notices", "previous room") : before, now_);
        }
        r.hasNotice = true;
    }
    if (r.hasNotice) {
        if (r.notice.summary.isEmpty())
            r.notice.summary = s.title;
        r.notice.body = lines.join(QLatin1Char('\n'));
    }
    return r;
}

bool ReminderPlanner::hasStream(const Session &session, const Schedule &schedule)
{
    if (session.doNotRecord)   // ADR-006: dann keinen Stream anbieten
        return false;
    const Room *room = schedule.roomByGuid(session.roomGuid);
    return room && !room->streamId.isEmpty();
}

ReminderPlanner::Result ReminderPlanner::due(const Schedule &schedule, const QHash<QString, SeenState> &marked,
                                             RecordingStatus::Mode mode, int leadMinutes, qint64 now,
                                             const QTimeZone &zone)
{
    Q_UNUSED(zone);
    Result r;
    const qint64 lead = qMax(0, leadMinutes) * 60;
    const bool startWanted = mode != RecordingStatus::OnEvent;
    auto consider = [&r](qint64 t, qint64 now_) {
        if (t > now_ && (r.nextDueUtc < 0 || t < r.nextDueUtc))
            r.nextDueUtc = t;
    };

    for (const Session &s : schedule.sessions) {
        auto it = marked.constFind(s.guid);
        // „(moved event)“: alte Hülle, die Session lebt unter neuer guid weiter (ADR-008)
        if (it == marked.constEnd() || s.startUtc < 0 || isMoved(s.title) || s.state == QLatin1String("CANCELED")
            || s.state == QLatin1String("DELETED"))
            continue;
        SeenState st = it.value();
        const bool stream = hasStream(s, schedule);
        const bool startMessage = startWanted && stream;
        const QString room = schedule.roomByGuid(s.roomGuid) ? schedule.roomByGuid(s.roomGuid)->name : QString();
        const RecordingStatus::Status status = RecordingStatus::compute(s, schedule.roomByGuid(s.roomGuid), false);
        // Raum in der Vorwarnung: außer bei Remote mit aufgezeichneter Session (ADR-006)
        const bool warnWithRoom = !room.isEmpty()
                                  && (mode != RecordingStatus::Remote || !stream || status != RecordingStatus::Yes);
        bool changed = false;

        // Bei Vorlauf 0 gibt es nur eine Meldung zum Beginn.
        const bool warningSeparate = lead > 0;
        if (warningSeparate && st.remindedForUtc != s.startUtc) {
            if (now >= s.startUtc - lead && now < s.startUtc) {
                Notice n;
                n.kind = Notice::Warning;
                n.guid = s.guid;
                n.roomGuid = s.roomGuid;
                n.startUtc = s.startUtc;
                const int minutes = int((s.startUtc - now + 59) / 60);
                n.summary = QCoreApplication::translate("Notices", "In %1 min: %2").arg(minutes).arg(s.title);
                n.body = warnWithRoom ? room : QString();
                n.openLive = stream && mode != RecordingStatus::OnEvent;
                r.notices << n;
                st.remindedForUtc = s.startUtc;
                changed = true;
            } else {
                consider(s.startUtc - lead, now);
            }
        }
        const bool atStart = startMessage || !warningSeparate;
        if (atStart && st.startNotifiedForUtc != s.startUtc) {
            if (now >= s.startUtc && now < s.startUtc + StartGraceSeconds) {
                Notice n;
                n.kind = Notice::Start;
                n.guid = s.guid;
                n.roomGuid = s.roomGuid;
                n.startUtc = s.startUtc;
                if (startMessage) {
                    n.summary = QCoreApplication::translate("Notices", "Live now: %1").arg(s.title);
                    n.body = mode == RecordingStatus::All ? room : QString();
                    n.openLive = true;
                } else {
                    n.summary = QCoreApplication::translate("Notices", "Now: %1").arg(s.title);
                    n.body = room;
                }
                r.notices << n;
                st.startNotifiedForUtc = s.startUtc;
                st.remindedForUtc = s.startUtc;
                changed = true;
            } else {
                consider(s.startUtc, now);
            }
        }
        if (changed)
            r.updated.insert(s.guid, st);
    }
    return r;
}
