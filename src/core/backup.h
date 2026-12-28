// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "progress.h"

#include <QByteArray>
#include <QString>
#include <QVector>

// Sicherung von Watchlist und Fortschritt als JSON-Datei (ADR-010).
// Format "chaosfish-backup", Version 1; Zeiten als ISO 8601 in UTC, Stellen in ms.
struct BackupEntry {
    QString guid;
    QString title;          // nur zur Orientierung in der Datei
    qint64 markedAt = 0;    // Unix-Sekunden; 0 = nicht markiert
    ProgressEntry progress; // isValid() == false: kein Fortschritt
};

namespace Backup {
constexpr int Version = 1;

QByteArray toJson(const QVector<BackupEntry> &entries, qint64 exportedAt, const QString &conference);
// false bei kaputter Datei, anderem Format oder neuerer Version; error nennt den Grund.
bool parse(const QByteArray &json, QVector<BackupEntry> *entries, QString *error);

// Zusammenführen beim Import: Der Stand mit dem neueren last_watched_at gewinnt,
// bei Gleichstand der vorhandene. Ein Vermerk „gesehen“ geht nie verloren.
ProgressEntry mergeProgress(const ProgressEntry &local, const ProgressEntry &incoming);
}
