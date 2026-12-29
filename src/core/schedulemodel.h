// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "progress.h"
#include "recordingstatus.h"
#include "schedule.h"

#include <QAbstractListModel>
#include <QHash>
#include <QSet>
#include <QTimeZone>
#include <QVariantList>

// Listenmodell für den Fahrplan (ADR-003) bzw. die Watchlist (ADR-004, onlyMarked).
// Sortiert nach Beginn, dann Raum. Zeiten in der Zeitzone der Veranstaltung (ADR-006).
// Filter: Modus, Unklare in Remote ausblenden, Congress-Tag, ausgeblendete Tracks, Suchtext.
// Die Watchlist zeigt alle markierten Sessions unabhängig von Modus und Tag.
class ScheduleModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(QString mode READ mode WRITE setMode NOTIFY modeChanged)
    Q_PROPERTY(bool hideUnknown READ hideUnknown WRITE setHideUnknown NOTIFY hideUnknownChanged)
    Q_PROPERTY(int dayIndex READ dayIndex WRITE setDayIndex NOTIFY dayIndexChanged)
    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY searchTextChanged)
    Q_PROPERTY(bool onlyMarked READ onlyMarked CONSTANT)
    Q_PROPERTY(QVariantList days READ days NOTIFY scheduleChanged)
    // Ausgeblendete Tracks, als Track-Name; "" steht für Sessions ohne Track.
    Q_PROPERTY(QStringList hiddenTracks READ hiddenTracks WRITE setHiddenTracks NOTIFY hiddenTracksChanged)
    // [{key, name, color, count, hidden}] nach Name, "Ohne Track" zuletzt
    Q_PROPERTY(QVariantList tracks READ tracks NOTIFY tracksChanged)
    // Gesamtfortschritt über alle sichtbaren Sessions mit Aufzeichnung (für die Watchlist):
    // {count, watchedCount, fraction 0..1, remainingMinutes}; Anteil nach Laufzeit.
    Q_PROPERTY(QVariantMap recordingSummary READ recordingSummary NOTIFY recordingSummaryChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    Q_PROPERTY(int totalCount READ totalCount NOTIFY countChanged)
    Q_PROPERTY(QString conferenceTitle READ conferenceTitle NOTIFY scheduleChanged)
    // Jetzt in Unix-Sekunden; die Watchlist ordnet danach „Läuft jetzt“ und „Demnächst“ zu.
    Q_PROPERTY(double now READ now WRITE setNow NOTIFY nowChanged)

public:
    enum Roles {
        GuidRole = Qt::UserRole + 1,
        TitleRole,
        SubtitleRole,
        TypeRole,
        TrackRole,
        TrackColorRole,
        RoomRole,
        PersonsRole,
        LanguagesRole,
        DayRole,
        DayIndexRole,
        StartTimeRole,
        EndTimeRole,
        StartUtcRole,
        EndUtcRole,
        RecordingStatusRole,
        MediaUrlRole,
        StateRole,
        UrlRole,
        SelfOrganizedRole,
        MarkedRole,
        RoomGuidRole,
        ProgressRole,          // 0..1, gesehen = 1
        WatchedRole,
        RemainingMinutesRole,  // 0 = unbekannt oder gesehen
        ResumeMsRole,          // Startposition für den Player
        WatchSectionRole,      // Watchlist: Name des Bereichs (ADR-004)
        WeekdayRole,           // kurzer Wochentag des Beginns, z. B. „Sa“
        MovedToGuidRole,       // „(moved event)“: guid der neu angelegten Session, sonst leer
        ViewCountRole,         // Klickzahl der Aufzeichnung auf media.ccc.de, 0 = unbekannt
    };

    // Bereiche der Watchlist in Anzeigereihenfolge (ADR-004)
    enum WatchSection { Running, Upcoming, ContinueWatching, ReadyToWatch, AwaitingRecording, Past, Watched };

    explicit ScheduleModel(bool onlyMarked = false, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setSchedule(const Schedule &schedule);
    const Schedule &schedule() const { return m_schedule; }
    const Session *sessionByGuid(const QString &guid) const;

    // guid -> Seite auf media.ccc.de; eine vorhandene Aufzeichnung ist Regel 1 in ADR-003.
    void setRecordings(const QHash<QString, QString> &links);
    // guid -> Klickzahl auf media.ccc.de (Seite „Aufzeichnungen“)
    void setViewCounts(const QHash<QString, int> &viewCounts);
    void setMarkedGuids(const QSet<QString> &guids);
    // Watchlist: markierte Sessions, die nicht mehr im Fahrplan stehen, mit dem zuletzt bekannten
    // Stand weiter zeigen (state "REMOVED", ADR-008).
    void setGhosts(const QVector<Session> &ghosts);
    // Abspielfortschritt der Aufzeichnungen (ADR-005)
    void setProgress(const QHash<QString, ProgressEntry> &progress);
    void updateProgress(const QString &guid, const ProgressEntry &entry);
    // Schwelle „gilt als gesehen ab“ in Prozent; entscheidet auch, wann erneutes Ansehen am Ende ist
    void setWatchedThreshold(double percent);
    void setMarked(const QString &guid, bool marked);
    double now() const { return double(m_now); }
    void setNow(double utc);
    WatchSection watchSection(int sessionIndex) const;
    static QString watchSectionName(WatchSection section);
    // Für das Cover: laufende, dann kommende Sessions der Liste (ohne Ausfälle), höchstens max.
    // [{guid, title, room, day, startTime, running}]
    Q_INVOKABLE QVariantList coverItems(double nowUtc, int max) const;

    QString mode() const;
    void setMode(const QString &mode);
    bool hideUnknown() const { return m_hideUnknown; }
    void setHideUnknown(bool hide);
    QStringList hiddenTracks() const;
    void setHiddenTracks(const QStringList &keys);
    Q_INVOKABLE void setTrackHidden(const QString &key, bool hidden);
    Q_INVOKABLE void showAllTracks();
    QVariantList tracks() const;
    QVariantMap recordingSummary() const { return m_summary; }
    int dayIndex() const { return m_dayIndex; }
    void setDayIndex(int index);
    QString searchText() const { return m_searchText; }
    void setSearchText(const QString &text);
    bool onlyMarked() const { return m_onlyMarked; }

    QVariantList days() const; // [{index, label}], ohne "Alle"
    int totalCount() const { return m_schedule.sessions.size(); }
    QString conferenceTitle() const { return m_schedule.title; }

    // Erste sichtbare Zeile, die zum Zeitpunkt utc noch nicht vorbei ist; -1 = keine Zeilen.
    static constexpr qint64 NowLookbackSeconds = 2 * 3600;
    Q_INVOKABLE int rowForTime(qint64 utc) const;
    // Sprungmarke „Jetzt läuft …“ bzw. „Als Nächstes“: guid der Zeile von rowForTime, aber nur,
    // wenn sie zum Zeitpunkt utc noch nicht vorbei ist und am selben Congress-Tag liegt.
    // Leer außerhalb des Congress, in der Watchlist und wenn der gewählte Tag ein anderer ist.
    Q_INVOKABLE QString nowGuid(qint64 utc) const;
    // Alle Werte einer Session per guid, unabhängig vom Filter (Detailseite, Matrix, Livestream).
    // Schlüssel wie die Rollennamen; leer, wenn es die Session nicht gibt.
    Q_INVOKABLE QVariantMap sessionDetails(const QString &guid) const;
    // Matrix eines Congress-Tags (Räume × Zeit) mit Modus-, Unklar- und Track-Filter, ohne Suche:
    // {rooms: [{guid, name}], sessions: [{guid, title, room (Spalte), startUtc, endUtc, trackColor,
    //  marked, state, startTime, endTime, persons}], startUtc, endUtc, gridStartUtc (volle Stunde),
    //  hours: ["10:00", "11:00", …] ab gridStartUtc}
    Q_INVOKABLE QVariantMap matrix(int dayIndex) const;
    // Zeile einer Session bzw. -1; für das Halten der Scrollposition über einen Reset.
    Q_INVOKABLE int rowForGuid(const QString &guid) const;
    Q_INVOKABLE QString guidAt(int row) const;
    // Congress-Tag zum Zeitpunkt utc; 0 = außerhalb der Veranstaltung.
    Q_INVOKABLE int dayIndexForTime(qint64 utc) const { return m_schedule.dayIndexFor(utc); }

    RecordingStatus::Status statusAt(int row) const;

signals:
    void modeChanged();
    void hideUnknownChanged();
    void hiddenTracksChanged();
    void tracksChanged();
    void recordingSummaryChanged();
    void dayIndexChanged();
    void searchTextChanged();
    void countChanged();
    void scheduleChanged();
    void nowChanged();

private:
    void prepare();      // nach neuem Fahrplan: Hilfswerte und Sortierung
    void computeStatus();
    void filter();       // m_visible neu berechnen
    void refilter();     // filter() mit Model-Reset und countChanged
    QString dayLabel(int sessionIndex) const;
    QVariant valueFor(int sessionIndex, int role) const;
    bool passesFilters(int sessionIndex) const; // Modus, Unklare, Tracks (nicht Tag, nicht Suche)

    bool m_onlyMarked;
    Schedule m_schedule;
    QVector<Session> m_ghosts;
    QHash<QString, ProgressEntry> m_progress;
    double m_threshold = Progress::DefaultThreshold;
    QVariantMap m_summary;
    qint64 m_now = 0;
    // nach Änderungen, die den Bereich verschieben können; sectionsBefore = sectionSnapshot() davor
    void refreshRows(const QVector<int> &sectionsBefore);
    QVector<int> sectionSnapshot() const;   // Bereich je sichtbarer Zeile
    void updateSummary();
    QTimeZone m_zone;
    QHash<QString, QString> m_recordings;
    QHash<QString, int> m_viewCounts;
    QSet<QString> m_marked;
    RecordingStatus::Mode m_mode = RecordingStatus::All;
    bool m_hideUnknown = false;
    QSet<QString> m_hiddenTracks;
    int m_dayIndex = 0;
    QString m_searchText;

    // pro Session-Index
    QVector<RecordingStatus::Status> m_status;
    QVector<QString> m_roomName;
    QVector<QString> m_trackName;
    QVector<QString> m_trackColor;
    QVector<int> m_sessionDay;
    QVector<QString> m_searchBlob; // klein geschrieben: Titel, Untertitel, Personen, Raum, Track

    QVector<int> m_sorted;  // Indizes in m_schedule.sessions, sortiert
    QVector<int> m_visible; // Teilmenge von m_sorted nach Filtern
};
