// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "notices.h"
#include "schedule.h"

#include <QObject>
#include <QTimer>

class BookmarkStore;
class ScheduleModel;

// Führt Erinnerungen (ADR-006) und Änderungsmeldungen (ADR-008) aus: Was fällig ist, entscheiden
// ReminderPlanner und ChangeDetector in src/core; hier werden Stand gespeichert und Meldungen
// an QML weitergegeben (Notifier.qml). Läuft nur, solange die App läuft (Store-Variante, ADR-007).
class ReminderService : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool remindersEnabled READ remindersEnabled WRITE setRemindersEnabled NOTIFY settingsChanged)
    Q_PROPERTY(bool changesEnabled READ changesEnabled WRITE setChangesEnabled NOTIFY settingsChanged)
    Q_PROPERTY(int leadMinutes READ leadMinutes WRITE setLeadMinutes NOTIFY settingsChanged)
    // Steht in der nächsten Stunde eine Meldung an? Dann weckt BackgroundJob öfter.
    Q_PROPERTY(bool dueSoon READ dueSoon NOTIFY nextDueChanged)
    Q_PROPERTY(double nextDueUtc READ nextDueUtc NOTIFY nextDueChanged)

public:
    ReminderService(BookmarkStore *store, ScheduleModel *scheduleModel, QObject *parent = nullptr);

    bool remindersEnabled() const { return m_remindersEnabled; }
    void setRemindersEnabled(bool on);
    bool changesEnabled() const { return m_changesEnabled; }
    void setChangesEnabled(bool on);
    int leadMinutes() const { return m_leadMinutes; }
    void setLeadMinutes(int minutes);
    bool dueSoon() const;
    double nextDueUtc() const { return double(m_nextDueUtc); }

    // Vom Hintergrund-Wecker (BackgroundJob): prüfen und bei Bedarf den Fahrplan neu holen.
    Q_INVOKABLE void wake();

public slots:
    // fromNetwork = false (Cache): Fehlende guids nicht als weiteren Abruf zählen (ADR-008).
    void setSchedule(const Schedule &schedule, bool fromNetwork);
    // Nach dem Einlesen: Vergleichsstände neu auswerten, damit Sessions außerhalb des
    // Fahrplans gleich in der Watchlist stehen (ADR-015)
    void recheck() { const Schedule s = m_schedule; setSchedule(s, false); }
    void check();

signals:
    // kind: "warning", "start", "change"
    void notify(const QString &kind, const QString &guid, const QString &summary, const QString &body,
                bool openLive, const QString &roomGuid,
                const QString &targetGuid);
    void ghostsChanged(const QVector<Session> &ghosts);
    void refreshWanted();
    void settingsChanged();
    void nextDueChanged();

private:
    RecordingStatus::Mode mode() const;
    void emitNotice(const Notice &n);
    bool eventRunning(qint64 now) const;

    BookmarkStore *m_store;
    ScheduleModel *m_scheduleModel;
    Schedule m_schedule;
    QTimeZone m_zone;
    bool m_remindersEnabled = true;
    bool m_changesEnabled = true;
    int m_leadMinutes = 10;
    qint64 m_nextDueUtc = -1;
    bool m_dueSoon = false;
    qint64 m_lastReportedDue = -1;
    qint64 m_lastRefreshWanted = 0;
    QTimer m_timer;
};
