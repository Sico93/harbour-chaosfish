// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "notices.h"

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

signals:
    void markedChanged(const QString &guid, bool marked);
    void countChanged();

private:
    bool migrate();
    bool exec(const QString &sql);

    QString m_connection;
    QString m_lastError;
    QSet<QString> m_marked;
};
