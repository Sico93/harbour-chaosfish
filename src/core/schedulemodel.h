// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "recordingstatus.h"
#include "schedule.h"

#include <QAbstractListModel>
#include <QSet>
#include <QTimeZone>

// Listenmodell für den Fahrplan, gefiltert nach Modus (ADR-003).
// Sortiert nach Beginn, dann Raum. Zeiten in der Zeitzone der Veranstaltung (ADR-006).
class ScheduleModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(QString mode READ mode WRITE setMode NOTIFY modeChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    Q_PROPERTY(int totalCount READ totalCount NOTIFY countChanged)
    Q_PROPERTY(QString conferenceTitle READ conferenceTitle NOTIFY scheduleChanged)

public:
    enum Roles {
        GuidRole = Qt::UserRole + 1,
        TitleRole,
        SubtitleRole,
        TypeRole,
        TrackRole,
        RoomRole,
        PersonsRole,
        LanguagesRole,
        DayRole,
        StartTimeRole,
        EndTimeRole,
        StartUtcRole,
        RecordingStatusRole,
        StateRole,
        UrlRole,
        SelfOrganizedRole,
    };

    explicit ScheduleModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setSchedule(const Schedule &schedule);
    const Schedule &schedule() const { return m_schedule; }

    // guids, zu denen media.ccc.de eine Aufzeichnung liefert (Regel 1 in ADR-003).
    void setRecordedGuids(const QSet<QString> &guids);

    QString mode() const;
    void setMode(const QString &mode);
    RecordingStatus::Mode modeEnum() const { return m_mode; }

    int totalCount() const { return m_schedule.sessions.size(); }
    QString conferenceTitle() const { return m_schedule.title; }

    RecordingStatus::Status statusAt(int row) const;

signals:
    void modeChanged();
    void countChanged();
    void scheduleChanged();

private:
    void rebuild();

    Schedule m_schedule;
    QTimeZone m_zone;
    QSet<QString> m_recorded;
    RecordingStatus::Mode m_mode = RecordingStatus::All;
    QVector<int> m_sorted;  // Indizes in m_schedule.sessions, sortiert
    QVector<int> m_visible; // Teilmenge von m_sorted nach Modusfilter
    QVector<RecordingStatus::Status> m_status; // pro Session-Index
};
