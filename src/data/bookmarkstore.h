// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "exchange.h"
#include "notices.h"
#include "progress.h"

#include <QHash>
#include <QObject>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVariantList>

// Listen, Markierungen und Fortschritt in SQLite (ADR-004, ADR-005, ADR-015).
// Eine Session ist markiert, solange sie auf mindestens einer Liste steht; dann gibt es ihre
// Zeile in bookmark (Vergleichsstand für Meldungen). markedChanged kommt nur, wenn sich das ändert.
class BookmarkStore : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    // Erhöht sich bei jeder Änderung an Listen oder ihrem Inhalt (für Bindungen in QML)
    Q_PROPERTY(int listsRevision READ listsRevision NOTIFY listsChanged)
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
    // true: auf die Standardliste; false: von allen Listen nehmen.
    Q_INVOKABLE bool setMarked(const QString &guid, bool marked);
    // Kehrt die Markierung um (wie setMarked) und liefert den neuen Zustand.
    Q_INVOKABLE bool toggle(const QString &guid);
    // Tipp auf den Stern (ADR-015): "added", "removed" oder "choose" (Auswahl „Auf Listen“ öffnen;
    // die Session wurde dann schon von der Standardliste genommen, falls sie dort stand).
    Q_INVOKABLE QString starTapped(const QString &guid);

    // Listen (ADR-015)
    struct ListInfo {
        QString id;
        QString name;
        qint64 createdAt = 0;
        bool isDefault = false;
    };
    QVector<ListInfo> lists() const { return m_lists; }
    int listsRevision() const { return m_listsRevision; }
    // [{id, name, count, isDefault}] in Anzeigereihenfolge
    Q_INVOKABLE QVariantList listModel() const;
    Q_INVOKABLE QString defaultListId() const;
    Q_INVOKABLE QString listName(const QString &listId) const;
    Q_INVOKABLE int listCount(const QString &listId) const { return m_entries.value(listId).size(); }
    // Legt eine Liste an und liefert ihre id, leer bei Fehler.
    Q_INVOKABLE QString createList(const QString &name);
    Q_INVOKABLE bool renameList(const QString &listId, const QString &name);
    Q_INVOKABLE bool setDefaultList(const QString &listId);
    // Die Standardliste lässt sich nicht löschen.
    Q_INVOKABLE bool deleteList(const QString &listId);
    Q_INVOKABLE QStringList listsOf(const QString &guid) const;
    Q_INVOKABLE bool isOnList(const QString &guid, const QString &listId) const;
    Q_INVOKABLE bool setOnList(const QString &guid, const QString &listId, bool on);
    QSet<QString> guidsOn(const QString &listId) const { return m_entries.value(listId); }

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
    // Austausch (ADR-015). Liste(n) mit ihren Sessions; Titel und Beginn aus dem Vergleichsstand.
    // Sicherung (kind backup): alle Listen und der Fortschritt aller Sessions.
    ExchangeFile exportLists(const QStringList &listIds, bool withProgress, const QString &conference) const;
    ExchangeFile exportBackup(const QString &conference) const;

    enum ListAction { Merge = 0, Replace = 1, Copy = 2 };
    enum ProgressMode { Furthest = 0, FromFile = 1, Single = 2 };
    struct ImportOptions {
        QHash<QString, int> listActions;     // für Listen, deren id es schon gibt; fehlt = Merge
        int progressMode = Furthest;
        QSet<QString> takeFromFile;          // bei Single: diese guids mit Stand aus der Datei, übrige bleiben lokal
        QSet<QString> knownGuids;            // Sessions im aktuellen Fahrplan
    };
    struct ImportResult {
        bool ok = false;
        int newLists = 0;
        int newMarks = 0;       // neu markiert (auf die erste Liste gekommen)
        int lostMarks = 0;      // durch Ersetzen von keiner Liste mehr
        int notInSchedule = 0;  // neu markiert, aber nicht im Fahrplan
        int progressChanged = 0;
    };
    // Liest ein, alles oder nichts. Meldet danach listsChanged, markedChanged, progressChanged.
    ImportResult importExchange(const ExchangeFile &file, const ImportOptions &options);
    double watchedThreshold() const { return m_threshold; }
    void setWatchedThreshold(double percent);

signals:
    void markedChanged(const QString &guid, bool marked);
    void countChanged();
    void progressChanged(const QString &guid, const ProgressEntry &entry);
    void watchedThresholdChanged();
    void listsChanged();

private:
    bool migrate();
    bool exec(const QString &sql);

    QString m_connection;
    QString m_lastError;
    QSet<QString> m_marked;                      // Vereinigung aller Listen
    QVector<ListInfo> m_lists;                   // Anzeigereihenfolge
    QHash<QString, QSet<QString>> m_entries;     // Liste -> guids
    int m_listsRevision = 0;
    bool loadLists();
    int listIndex(const QString &listId) const;
    bool onAnyList(const QString &guid) const;
    // Schreibt Mitgliedschaft und hält bookmark passend; changed sammelt Wechsel der Markierung.
    bool writeEntry(const QString &listId, const QString &guid, bool on, qint64 addedAt,
                    QHash<QString, bool> *changed);
    void finishChanges(const QHash<QString, bool> &changed);
    double m_threshold = Progress::DefaultThreshold;
    bool writeProgress(const QString &guid, const ProgressEntry &e, bool notify = true);
};
