// SPDX-License-Identifier: GPL-3.0-or-later
#include "backupservice.h"

#include "bookmarkstore.h"
#include "exchange.h"
#include "schedulemodel.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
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

namespace {
// Titel und Beginn aus dem Fahrplan, wo bekannt; sonst bleibt der gespeicherte Vergleichsstand
void fillFromSchedule(ExchangeFile *f, const ScheduleModel *schedule)
{
    for (ExchangeSession &s : f->sessions) {
        if (const Session *cur = schedule->sessionByGuid(s.guid)) {
            s.title = cur->title;
            s.startUtc = cur->startUtc;
        }
    }
}

QString stamp()
{
    return QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd-HHmm"));
}
} // namespace

QByteArray BackupService::backupJson() const
{
    ExchangeFile f = m_store->exportBackup(m_conference);
    fillFromSchedule(&f, m_schedule);
    return Exchange::toJson(f);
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

QVariantMap BackupService::writeExport(const QString &name, const ExchangeFile &file)
{
    QVariantMap r;
    const QString path = folder() + QLatin1Char('/') + name;
    QString error;
    const bool ok = writeFile(path, Exchange::toJson(file), &error);
    r.insert(QStringLiteral("ok"), ok);
    r.insert(QStringLiteral("path"), path);
    r.insert(QStringLiteral("count"), file.sessions.size());
    r.insert(QStringLiteral("error"), error);
    return r;
}

QVariantMap BackupService::exportBackup()
{
    ExchangeFile f = m_store->exportBackup(m_conference);
    fillFromSchedule(&f, m_schedule);
    return writeExport(QStringLiteral("chaosfish-backup-%1.json").arg(stamp()), f);
}

QVariantMap BackupService::exportList(const QString &listId, bool withProgress)
{
    ExchangeFile f = m_store->exportLists(QStringList() << listId, withProgress, m_conference);
    fillFromSchedule(&f, m_schedule);
    // Der Filter beim Einlesen erwartet „chaosfish*.json“
    const QString name = QStringLiteral("chaosfish-liste-%1-%2.json")
                             .arg(Exchange::fileSafeName(m_store->listName(listId)), stamp());
    return writeExport(name, f);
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

bool BackupService::readFile(const QString &path, ExchangeFile *file, QString *error) const
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        *error = f.errorString();
        return false;
    }
    return Exchange::parse(f.readAll(), file, error);
}

QString BackupService::progressText(double positionMs, double durationMs, bool watched) const
{
    if (watched)
        return tr("gesehen");
    if (durationMs > 0)
        return tr("%1 %").arg(qRound(positionMs * 100.0 / durationMs));
    return tr("%n min", "", qRound(positionMs / 60000.0));
}

QVariantMap BackupService::inspect(const QString &path) const
{
    QVariantMap r;
    ExchangeFile file;
    QString error;
    if (!readFile(path, &file, &error)) {
        r.insert(QStringLiteral("ok"), false);
        r.insert(QStringLiteral("error"), error);
        return r;
    }
    QVariantList lists;
    const QString standard = m_store->defaultListId();
    for (const ExchangeList &l : file.lists) {
        // wie BookmarkStore::importExchange: ohne id oder fremde Standardliste -> eigene Standardliste
        QString target = l.id;
        if (target.isEmpty() || (l.isDefault && m_store->listName(target).isEmpty()))
            target = standard;
        QVariantMap m;
        m.insert(QStringLiteral("id"), target);
        m.insert(QStringLiteral("name"), l.name.isEmpty() ? m_store->listName(standard) : l.name);
        m.insert(QStringLiteral("count"), l.entries.size());
        const QString localName = m_store->listName(target);
        m.insert(QStringLiteral("exists"), !localName.isEmpty());
        m.insert(QStringLiteral("localName"), localName);
        lists << m;
    }
    QSet<QString> onLists;
    for (const ExchangeList &l : file.lists) {
        for (const ExchangeEntry &e : l.entries)
            onLists.insert(e.guid);
    }
    int notInSchedule = 0;
    for (const QString &guid : onLists) {
        if (!m_schedule->sessionByGuid(guid) && !m_store->isMarked(guid))
            ++notInSchedule;
    }
    QVariantList differing;
    for (const ExchangeSession &s : file.sessions) {
        const ProgressEntry local = m_store->progress(s.guid);
        if (!Exchange::differs(local, s.progress))
            continue;
        const Session *cur = m_schedule->sessionByGuid(s.guid);
        QVariantMap m;
        m.insert(QStringLiteral("guid"), s.guid);
        m.insert(QStringLiteral("title"), cur ? cur->title : (s.title.isEmpty() ? s.guid : s.title));
        m.insert(QStringLiteral("localText"), local.isValid()
                     ? progressText(local.positionMs, local.durationMs, local.watchedAt > 0) : tr("nichts"));
        m.insert(QStringLiteral("fileText"), progressText(s.progress.positionMs, s.progress.durationMs, s.progress.watchedAt > 0));
        m.insert(QStringLiteral("fileIsFurther"), !Exchange::sameProgress(Exchange::furthest(local, s.progress), local));
        differing << m;
    }
    r.insert(QStringLiteral("ok"), true);
    r.insert(QStringLiteral("kind"), file.kind);
    r.insert(QStringLiteral("exportedAt"), file.exportedAt > 0
                 ? QLocale().toString(QDateTime::fromMSecsSinceEpoch(file.exportedAt * 1000), QLocale::ShortFormat)
                 : QString());
    r.insert(QStringLiteral("lists"), lists);
    r.insert(QStringLiteral("sessions"), onLists.size());
    r.insert(QStringLiteral("progress"), file.progressCount());
    r.insert(QStringLiteral("notInSchedule"), notInSchedule);
    r.insert(QStringLiteral("differing"), differing);
    return r;
}

QVariantMap BackupService::importFile(const QString &path, const QVariantMap &listActions, int progressMode,
                                      const QStringList &takeFromFile)
{
    QVariantMap r;
    r.insert(QStringLiteral("ok"), false);
    ExchangeFile file;
    QString error;
    if (!readFile(path, &file, &error)) {
        r.insert(QStringLiteral("error"), error);
        return r;
    }
    // Vorher den eigenen Stand sichern (ADR-010)
    if (!writeFile(m_dataDir + QStringLiteral("/sicherung-vor-import.json"), backupJson(), &error)) {
        r.insert(QStringLiteral("error"), tr("Eigene Sicherung vor dem Einlesen fehlgeschlagen: %1").arg(error));
        return r;
    }
    BookmarkStore::ImportOptions opt;
    for (auto it = listActions.constBegin(); it != listActions.constEnd(); ++it)
        opt.listActions.insert(it.key(), it.value().toInt());
    opt.progressMode = qBound(0, progressMode, 2);
    for (const QString &g : takeFromFile)
        opt.takeFromFile.insert(g);
    for (const Session &s : m_schedule->schedule().sessions)
        opt.knownGuids.insert(s.guid);
    const BookmarkStore::ImportResult ir = m_store->importExchange(file, opt);
    r.insert(QStringLiteral("ok"), ir.ok);
    r.insert(QStringLiteral("error"), ir.ok ? QString() : m_store->lastError());
    r.insert(QStringLiteral("newLists"), ir.newLists);
    r.insert(QStringLiteral("newMarks"), ir.newMarks);
    r.insert(QStringLiteral("lostMarks"), ir.lostMarks);
    r.insert(QStringLiteral("notInSchedule"), ir.notInSchedule);
    r.insert(QStringLiteral("progressChanged"), ir.progressChanged);
    if (ir.ok)
        emit imported();
    return r;
}
