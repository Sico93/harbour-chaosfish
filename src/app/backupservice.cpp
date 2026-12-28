// SPDX-License-Identifier: GPL-3.0-or-later
#include "backupservice.h"

#include "backup.h"
#include "bookmarkstore.h"
#include "schedulemodel.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>

BackupService::BackupService(BookmarkStore *store, const ScheduleModel *schedule, const QString &dataDir,
                             const QString &conference, QObject *parent)
    : QObject(parent)
    , m_store(store)
    , m_schedule(schedule)
    , m_dataDir(dataDir)
    , m_conference(conference)
{
}

QString BackupService::folder() const
{
    return QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
}

QByteArray BackupService::currentJson() const
{
    QVector<BackupEntry> entries = m_store->backupEntries();
    for (BackupEntry &e : entries) {
        if (const Session *s = m_schedule->sessionByGuid(e.guid))
            e.title = s->title;
    }
    return Backup::toJson(entries, QDateTime::currentMSecsSinceEpoch() / 1000, m_conference);
}

bool BackupService::writeFile(const QString &path, const QByteArray &data, QString *error)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile f(path);
    if (!f.open(QIODevice::WriteOnly) || f.write(data) != data.size() || !f.commit()) {
        *error = f.errorString();
        return false;
    }
    return true;
}

QVariantMap BackupService::exportBackup()
{
    QVariantMap r;
    const QString name = QStringLiteral("chaosfish-backup-%1.json")
                             .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd-HHmm")));
    const QString path = folder() + QLatin1Char('/') + name;
    QString error;
    const bool ok = writeFile(path, currentJson(), &error);
    r.insert(QStringLiteral("ok"), ok);
    r.insert(QStringLiteral("path"), path);
    r.insert(QStringLiteral("count"), m_store->backupEntries().size());
    r.insert(QStringLiteral("error"), error);
    return r;
}

QVariantList BackupService::listBackups() const
{
    QVariantList out;
    const QFileInfoList files = QDir(folder()).entryInfoList(QStringList() << QStringLiteral("chaosfish*.json"),
                                                            QDir::Files | QDir::Readable, QDir::Time);
    for (const QFileInfo &fi : files) {
        QVariantMap m;
        m.insert(QStringLiteral("path"), fi.absoluteFilePath());
        m.insert(QStringLiteral("name"), fi.fileName());
        m.insert(QStringLiteral("modified"), QLocale().toString(fi.lastModified(), QLocale::ShortFormat));
        out.append(m);
    }
    return out;
}

QVariantMap BackupService::inspect(const QString &path) const
{
    QVariantMap r;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        r.insert(QStringLiteral("ok"), false);
        r.insert(QStringLiteral("error"), f.errorString());
        return r;
    }
    const QByteArray data = f.readAll();
    QVector<BackupEntry> entries;
    QString error;
    if (!Backup::parse(data, &entries, &error)) {
        r.insert(QStringLiteral("ok"), false);
        r.insert(QStringLiteral("error"), error);
        return r;
    }
    int marks = 0, progress = 0;
    for (const BackupEntry &e : entries) {
        if (e.markedAt > 0)
            ++marks;
        if (e.progress.isValid())
            ++progress;
    }
    const QString exported = QJsonDocument::fromJson(data).object().value(QStringLiteral("exported_at")).toString();
    const QDateTime dt = QDateTime::fromString(exported, Qt::ISODate);
    r.insert(QStringLiteral("ok"), true);
    r.insert(QStringLiteral("marks"), marks);
    r.insert(QStringLiteral("progress"), progress);
    r.insert(QStringLiteral("exportedAt"), dt.isValid() ? QLocale().toString(dt.toLocalTime(), QLocale::ShortFormat) : QString());
    return r;
}

QVariantMap BackupService::importBackup(const QString &path)
{
    QVariantMap r;
    r.insert(QStringLiteral("ok"), false);
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        r.insert(QStringLiteral("error"), f.errorString());
        return r;
    }
    QVector<BackupEntry> entries;
    QString error;
    if (!Backup::parse(f.readAll(), &entries, &error)) {
        r.insert(QStringLiteral("error"), error);
        return r;
    }
    // Vorher den eigenen Stand sichern (ADR-010)
    if (!writeFile(m_dataDir + QStringLiteral("/sicherung-vor-import.json"), currentJson(), &error)) {
        r.insert(QStringLiteral("error"), tr("Eigene Sicherung vor dem Import fehlgeschlagen: %1").arg(error));
        return r;
    }
    QSet<QString> known;
    for (const Session &s : m_schedule->schedule().sessions)
        known.insert(s.guid);
    const BookmarkStore::ImportResult ir = m_store->importBackup(entries, known);
    r.insert(QStringLiteral("ok"), ir.ok);
    r.insert(QStringLiteral("error"), ir.ok ? QString() : m_store->lastError());
    r.insert(QStringLiteral("newMarks"), ir.newMarks);
    r.insert(QStringLiteral("skippedMarks"), ir.skippedMarks);
    r.insert(QStringLiteral("progressChanged"), ir.progressChanged);
    return r;
}
