// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QHash>
#include <QString>
#include <QStringList>
#include <QVector>
#include <QMetaType>

// Internes Fahrplanmodell, unabhängig vom Quellformat (ADR-002).
// Zeiten in Sekunden seit 1970 (UTC); -1 = unbekannt.

struct Room
{
    QString guid;
    QString name;
    QString slug;
    QString recording; // Rohwert aus features.recording, leer = keine Angabe
    QString streamId;  // rooms[].stream.id, z. B. "s1" (ADR-006)
    QString linksJson; // rooms[].links als JSON, u. a. c3nav (ADR-011)
};

struct Track
{
    QString slug;
    QString name;
    QString color; // "#rrggbb" aus conference.tracks[].colors.dark, leer = keine Angabe
};

// Ein Congress-Tag laut conference.days, z. B. 06:00 bis 06:00 Ortszeit.
struct Day
{
    int index = 0;  // ab 1
    QString date;   // "2026-12-27"
    qint64 startUtc = -1;
    qint64 endUtc = -1;
};

struct Session
{
    QString guid;
    QString slug;
    QString title;
    QString subtitle;
    QString type;      // TALK, WORKSHOP, OTHER, ...
    QString track;     // Track-Slug (bzw. Name, falls die Quelle nur einen Text liefert)
    QString state;     // CANCELED, DELAYED, DELETED oder leer
    QString roomGuid;  // leer = kein Raum (room: null)
    QString url;
    QStringList persons;
    QStringList languages;
    // Bei „(moved event)“: Slug der neu angelegten Session aus dem Link in der Beschreibung (ADR-008)
    QString movedToSlug;
    // Kurzfassung und Beschreibung (Markdown) aus dem Fahrplan; Beschreibung je Sprache
    // ("de", "en"; Schlüssel leer, wenn die Quelle nur einen Text liefert)
    QString abstract;
    QHash<QString, QString> descriptions;
    // Beschreibung in der Sprache der Oberfläche, sonst in einer Sprache der Session, sonst Englisch,
    // sonst irgendeine; leer, wenn es keine gibt
    QString descriptionFor(const QString &uiLanguage) const;
    qint64 startUtc = -1;
    qint64 endUtc = -1;
    bool doNotRecord = false;
    bool selfOrganized = false;
};

struct Schedule
{
    QString acronym;
    QString title;
    QString version;
    QString timeZone;  // IANA-Name, z. B. "Europe/Berlin"
    QVector<Room> rooms;
    QVector<Track> tracks;
    QVector<Day> days;
    QVector<Session> sessions;

    const Room *roomByGuid(const QString &guid) const;
    const Track *trackBySlug(const QString &slug) const;
    const Session *sessionBySlug(const QString &slug) const;
    // Index des Congress-Tags, in dem utc liegt; 0 = keiner.
    int dayIndexFor(qint64 utc) const;
};

Q_DECLARE_METATYPE(Schedule)
