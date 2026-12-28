// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "backup.h"
#include "notices.h"
#include "progress.h"

#include <QHash>
#include <QObject>
#include <QSet>
#include <QString>

// Markierungen in SQLite (ADR-004, Tabelle bookmark aus Abschnitt 10 des Entwurfs).
// Später kommen dort die Tabellen für Fortschritt und Einstellungen dazu.
class BookmarkStore : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    // Ab diesem Anteil in Prozent gilt eine Aufzeichnung als gesehen (ADR-005)
    Q_PROPERTY(double watchedThreshold READ watchedThreshold WRITE setWatchedThreshold NOTIFY watchedThresholdChanged)

public:
    explicit BookmarkStore(QObject *parent = nullptr);
    ~BookmarkStore() override;

    // Öffnet bzw. legt die Datenbank an; false, wenn SQLite nicht verfügbar ist.
    bool open(const QString &path);
    QString lastError() const { return m_lastError; }

    QSet<QString> all() const { return m_marked; }
    int count() const { return m_marked.size(); }

    Q_INVOKABLE bool isMarked(const QString &guid) const { return m_marked.contains(guid); }
    Q_INVOKABLE bool setMarked(const QString &guid, bool marked);
    // Kehrt die Markierung um und liefert den neuen Zustand.
    Q_INVOKABLE bool toggle(const QString &guid);

    // Zuletzt bekannter Stand einer markierten Session: Grundlage für Änderungsmeldungen (ADR-008)
    // und dafür, dass markierte Sessions nicht unbemerkt verschwinden.
    // Dazu, was schon gemeldet wurde (ADR-006). Struktur aus src/core/notices.h.
    using Seen = SeenState;
    bool updateSeen(const QString &guid, const Seen &seen);
    bool seen(const QString &guid, Seen *out) const;
    // Alle Markierungen mit ihrem Stand, für Erinnerungen und Änderungsmeldungen.
    QHash<QString, SeenState> states() const;

    // Abspielfortschritt (ADR-005), Tabelle progress, unabhängig von der Markierung.
    QHash<QString, ProgressEntry> progressAll() const;
    ProgressEntry progress(const QString &guid) const;
    Q_INVOKABLE void saveProgress(const QString &guid, double positionMs, double durationMs);
    Q_INVOKABLE double resumePosition(const QString &guid) const;
    Q_INVOKABLE void setWatched(const QString &guid, bool watched);
    Q_INVOKABLE void resetProgress(const QString &guid);
    // Sicherung (ADR-010): Markierungen und Fortschritt, ohne Titel
    QVector<BackupEntry> backupEntries() const;
    struct ImportResult {
        bool ok = false;
        int newMarks = 0;       // neu markiert
        int skippedMarks = 0;   // markiert in der Datei, aber nicht im aktuellen Fahrplan
        int progressChanged = 0;
    };
    // Führt eine Sicherung zusammen, alles oder nichts. Markierungen nur für knownGuids
    // (Sessions im Fahrplan), Fortschritt immer. Meldet danach markedChanged/progressChanged.
    ImportResult importBackup(const QVector<BackupEntry> &entries, const QSet<QString> &knownGuids);
    double watchedThreshold() const { return m_threshold; }
    void setWatchedThreshold(double percent);

signals:
    void markedChanged(const QString &guid, bool marked);
    void countChanged();
    void progressChanged(const QString &guid, const ProgressEntry &entry);
    void watchedThresholdChanged();

private:
    bool migrate();
    bool exec(const QString &sql);

    QString m_connection;
    QString m_lastError;
    QSet<QString> m_marked;
    double m_threshold = Progress::DefaultThreshold;
    bool writeProgress(const QString &guid, const ProgressEntry &e, bool notify = true);
};
