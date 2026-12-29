// SPDX-License-Identifier: GPL-3.0-or-later
#include "reminderservice.h"

#include "bookmarkstore.h"
#include "schedulemodel.h"

#include <QDateTime>

namespace {
qint64 nowUtc()
{
    return QDateTime::currentMSecsSinceEpoch() / 1000;
}
}

ReminderService::ReminderService(BookmarkStore *store, ScheduleModel *scheduleModel, QObject *parent)
    : QObject(parent)
    , m_store(store)
    , m_scheduleModel(scheduleModel)
{
    // Solange die App wach ist, reicht ein Timer; schläft das Gerät, weckt BackgroundJob (Notifier.qml).
    m_timer.setInterval(30 * 1000);
    connect(&m_timer, &QTimer::timeout, this, &ReminderService::wake);
    m_timer.start();
    m_lastRefreshWanted = nowUtc(); // beim Start holt main.cpp den Fahrplan ohnehin
    connect(m_scheduleModel, &ScheduleModel::modeChanged, this, &ReminderService::check);
    connect(m_store, &BookmarkStore::markedChanged, this, &ReminderService::check);
}

RecordingStatus::Mode ReminderService::mode() const
{
    return RecordingStatus::modeFromString(m_scheduleModel->mode());
}

void ReminderService::setRemindersEnabled(bool on)
{
    if (on == m_remindersEnabled)
        return;
    m_remindersEnabled = on;
    emit settingsChanged();
    check();
}

void ReminderService::setChangesEnabled(bool on)
{
    if (on == m_changesEnabled)
        return;
    m_changesEnabled = on;
    emit settingsChanged();
}

void ReminderService::setLeadMinutes(int minutes)
{
    minutes = qBound(0, minutes, 60);
    if (minutes == m_leadMinutes)
        return;
    m_leadMinutes = minutes;
    emit settingsChanged();
    check();
}

bool ReminderService::dueSoon() const
{
    return m_nextDueUtc > 0 && m_nextDueUtc - nowUtc() < 3600;
}

bool ReminderService::eventRunning(qint64 now) const
{
    if (m_schedule.days.isEmpty())
        return false;
    return now >= m_schedule.days.first().startUtc && now < m_schedule.days.last().endUtc;
}

void ReminderService::emitNotice(const Notice &n)
{
    const QString kind = n.kind == Notice::Warning ? QStringLiteral("warning")
                       : n.kind == Notice::Start   ? QStringLiteral("start")
                                                   : QStringLiteral("change");
    emit notify(kind, n.guid, n.summary, n.body, n.openLive, n.roomGuid, n.targetGuid);
}

void ReminderService::setSchedule(const Schedule &schedule, bool fromNetwork)
{
    m_schedule = schedule;
    m_zone = QTimeZone(schedule.timeZone.toUtf8());
    if (!m_zone.isValid())
        m_zone = QTimeZone::systemTimeZone();

    // Änderungen an markierten Sessions gegen den gespeicherten Stand (ADR-008)
    QHash<QString, const Session *> byGuid;
    for (const Session &s : m_schedule.sessions)
        byGuid.insert(s.guid, &s);
    const qint64 now = nowUtc();
    const QHash<QString, SeenState> states = m_store->states();
    QVector<Session> ghosts;
    for (auto it = states.constBegin(); it != states.constEnd(); ++it) {
        const Session *current = byGuid.value(it.key());
        // Derselbe Stand aus dem Cache darf das Fehlen nicht ein zweites Mal zählen.
        if (!current && !fromNetwork && it.value().state != QLatin1String("REMOVED")
            && it.value().state != QLatin1String("IMPORTED")) {
            continue;
        }
        const ChangeDetector::Result r = ChangeDetector::compare(it.key(), current, it.value(),
                                                                 m_schedule, mode(), now, m_zone);
        m_store->updateSeen(it.key(), r.next);
        if (r.hasNotice && m_changesEnabled)
            emitNotice(r.notice);
        const bool absent = r.next.state == QLatin1String("REMOVED") || (!current && r.next.state == QLatin1String("IMPORTED"));
        if (absent && !r.next.title.isEmpty()) {
            Session g;
            g.guid = it.key();
            g.title = r.next.title;
            g.roomGuid = r.next.roomGuid;
            g.startUtc = r.next.startUtc;
            g.endUtc = r.next.startUtc;
            g.state = QStringLiteral("REMOVED");
            ghosts << g;
        }
    }
    emit ghostsChanged(ghosts);
    check();
}

void ReminderService::check()
{
    qint64 next = -1;
    if (m_remindersEnabled && !m_schedule.sessions.isEmpty()) {
        const ReminderPlanner::Result r = ReminderPlanner::due(m_schedule, m_store->states(), mode(),
                                                               m_leadMinutes, nowUtc(), m_zone);
        for (auto it = r.updated.constBegin(); it != r.updated.constEnd(); ++it)
            m_store->updateSeen(it.key(), it.value());
        for (const Notice &n : r.notices)
            emitNotice(n);
        next = r.nextDueUtc;
    }
    // Auch melden, wenn nur die Zeit vergangen ist und „bald fällig“ umkippt,
    // sonst weckt BackgroundJob weiter nur alle 15 Minuten.
    m_nextDueUtc = next;
    const bool soon = dueSoon();
    if (next != m_lastReportedDue || soon != m_dueSoon) {
        m_lastReportedDue = next;
        m_dueSoon = soon;
        emit nextDueChanged();
    }
}

void ReminderService::wake()
{
    check();
    // Während der Veranstaltung höchstens alle 15 Minuten den Fahrplan holen (ADR-008).
    const qint64 now = nowUtc();
    if (eventRunning(now) && now - m_lastRefreshWanted >= 15 * 60) {
        m_lastRefreshWanted = now;
        emit refreshWanted();
    }
}
