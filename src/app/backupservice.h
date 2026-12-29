// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QObject>
#include <QVariantList>
#include <QVariantMap>

class BookmarkStore;
class ScheduleModel;
struct ExchangeFile;

// Sicherung und geteilte Listen als Datei in ~/Documents (ADR-010, ADR-015).
// Sailjail: Berechtigung Documents. Eingelesen wird nur aus diesem Ordner.
class BackupService : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString folder READ folder CONSTANT)

public:
    BackupService(BookmarkStore *store, const ScheduleModel *schedule, const QString &dataDir,
                  const QString &conference, QObject *parent = nullptr);

    QString folder() const;

    // Sicherung aller Listen und des Fortschritts: {ok, path, count, error}
    Q_INVOKABLE QVariantMap exportBackup();
    // Eine Liste als Datei zum Teilen: {ok, path, count, error}
    Q_INVOKABLE QVariantMap exportList(const QString &listId, bool withProgress);
    // Dateien chaosfish*.json im Ordner, neueste zuerst: [{path, name, modified}]
    Q_INVOKABLE QVariantList listBackups() const;
    // Inhalt vor dem Einlesen: {ok, error, kind, exportedAt, lists: [{id, name, count, exists, localName}],
    //  sessions, progress, notInSchedule, differing: [{guid, title, localText, fileText, fileIsFurther}]}
    Q_INVOKABLE QVariantMap inspect(const QString &path) const;
    // Liest ein; listActions: id -> 0 Zusammenführen, 1 Ersetzen, 2 Kopie; progressMode: 0 weitester Stand,
    // 1 alle aus der Datei, 2 einzeln (takeFromFile: guids mit Stand aus der Datei).
    // Vorher automatische Sicherung im App-Ordner. {ok, error, newLists, newMarks, lostMarks, notInSchedule, progressChanged}
    Q_INVOKABLE QVariantMap importFile(const QString &path, const QVariantMap &listActions, int progressMode,
                                       const QStringList &takeFromFile);

signals:
    void imported();

private:
    bool readFile(const QString &path, ExchangeFile *file, QString *error) const;
    QByteArray backupJson() const;
    QString progressText(double positionMs, double durationMs, bool watched) const;
    static bool writeFile(const QString &path, const QByteArray &data, QString *error);
    QVariantMap writeExport(const QString &name, const ExchangeFile &file);

    BookmarkStore *m_store;
    const ScheduleModel *m_schedule;
    QString m_dataDir;
    QString m_conference;
};
