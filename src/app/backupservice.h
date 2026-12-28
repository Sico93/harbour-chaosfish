// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QObject>
#include <QVariantList>
#include <QVariantMap>

class BookmarkStore;
class ScheduleModel;

// Sicherung von Watchlist und Fortschritt als Datei in ~/Documents (ADR-010).
// Sailjail: Berechtigung Documents. Import nur aus diesem Ordner.
class BackupService : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString folder READ folder CONSTANT)

public:
    BackupService(BookmarkStore *store, const ScheduleModel *schedule, const QString &dataDir,
                  const QString &conference, QObject *parent = nullptr);

    QString folder() const;

    // Schreibt eine neue Sicherung; {ok, path, count, error}
    Q_INVOKABLE QVariantMap exportBackup();
    // Sicherungen im Ordner, neueste zuerst: [{path, name, modified}]
    Q_INVOKABLE QVariantList listBackups() const;
    // Inhalt einer Datei vor dem Import: {ok, error, marks, progress, exportedAt}
    Q_INVOKABLE QVariantMap inspect(const QString &path) const;
    // Führt zusammen, vorher automatische Sicherung im App-Ordner:
    // {ok, error, newMarks, skippedMarks, progressChanged}
    Q_INVOKABLE QVariantMap importBackup(const QString &path);

private:
    QByteArray currentJson() const;
    static bool writeFile(const QString &path, const QByteArray &data, QString *error);

    BookmarkStore *m_store;
    const ScheduleModel *m_schedule;
    QString m_dataDir;
    QString m_conference;
};
