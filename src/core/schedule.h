// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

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

struct Session
{
    QString guid;
    QString slug;
    QString title;
    QString subtitle;
    QString type;      // TALK, WORKSHOP, OTHER, ...
    QString track;
    QString state;     // CANCELED, DELAYED, DELETED oder leer
    QString roomGuid;  // leer = kein Raum (room: null)
    QString url;
    QStringList persons;
    QStringList languages;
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
    QVector<Session> sessions;

    const Room *roomByGuid(const QString &guid) const;
};

Q_DECLARE_METATYPE(Schedule)
