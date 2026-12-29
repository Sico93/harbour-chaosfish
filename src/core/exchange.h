// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "progress.h"

#include <QByteArray>
#include <QString>
#include <QVector>

// Austauschformat für Listen und Sicherung (ADR-015), Format "chaosfish" Version 2.
// Liest außerdem "chaosfish-backup" Version 1 (ADR-010). Zeiten als ISO 8601 in UTC, Stellen in ms.
struct ExchangeEntry {
    QString guid;
    qint64 addedAt = 0;          // Unix-Sekunden
};

struct ExchangeList {
    QString id;                  // leer = Standardliste (nur aus Version 1)
    QString name;
    qint64 createdAt = 0;
    bool isDefault = false;      // nur in Sicherungen: Standardliste des Geräts
    QVector<ExchangeEntry> entries;
};

struct ExchangeSession {
    QString guid;
    QString conference;
    QString title;               // zur Orientierung und für Sessions, die nicht im Fahrplan stehen
    qint64 startUtc = -1;        // -1 = unbekannt
    ProgressEntry progress;      // isValid() == false: kein Fortschritt
};

struct ExchangeFile {
    QString kind;                // Exchange::KindList oder Exchange::KindBackup
    int version = 0;             // gelesene Version; 1 = alte Sicherung
    qint64 exportedAt = 0;
    QVector<ExchangeList> lists;
    QVector<ExchangeSession> sessions;   // jede guid höchstens einmal

    const ExchangeSession *session(const QString &guid) const;
    int progressCount() const;
};

namespace Exchange {
constexpr int Version = 2;
extern const char *const KindList;
extern const char *const KindBackup;

QByteArray toJson(const ExchangeFile &file);
// false bei kaputter Datei, anderem Format oder neuerer Version; error nennt den Grund.
bool parse(const QByteArray &json, ExchangeFile *file, QString *error);

// Fortschritt beim Einlesen (ADR-015). In beiden Fällen geht „gesehen“ nie verloren,
// bei zwei Vermerken zählt der frühere, eine fehlende Dauer kommt von der anderen Seite.
// Weitester Stand: gesehen vor jeder Position, sonst die größere Position; Gleichstand: lokal.
ProgressEntry furthest(const ProgressEntry &local, const ProgressEntry &incoming);
// Stand aus der Datei: ersetzt Position, Dauer und letzte Wiedergabe.
ProgressEntry fromFile(const ProgressEntry &local, const ProgressEntry &incoming);
// true, wenn die Datei einen Fortschritt hat, der sich vom lokalen unterscheidet
// (dann ist „Einzeln wählen“ für diese Session nötig).
bool differs(const ProgressEntry &local, const ProgressEntry &incoming);
bool sameProgress(const ProgressEntry &a, const ProgressEntry &b);

// Neue Listen-id (UUID ohne Klammern)
QString newId();
// Listenname als Teil eines Dateinamens: Buchstaben, Ziffern und Bindestriche, höchstens 40 Zeichen
QString fileSafeName(const QString &name);
}
