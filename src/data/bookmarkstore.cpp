// SPDX-License-Identifier: GPL-3.0-or-later
#include "bookmarkstore.h"

#include <QDateTime>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {
int s_connectionCounter = 0;
}

BookmarkStore::BookmarkStore(QObject *parent)
    : QObject(parent)
    , m_connection(QStringLiteral("chaosfish-%1").arg(++s_connectionCounter))
{
}

BookmarkStore::~BookmarkStore()
{
    {
        QSqlDatabase db = QSqlDatabase::database(m_connection, false);
        if (db.isOpen())
            db.close();
    }
    QSqlDatabase::removeDatabase(m_connection);
}

bool BookmarkStore::exec(const QString &sql)
{
    QSqlQuery q(QSqlDatabase::database(m_connection));
    if (!q.exec(sql)) {
        m_lastError = q.lastError().text();
        return false;
    }
    return true;
}

bool BookmarkStore::open(const QString &path)
{
    if (!QSqlDatabase::isDriverAvailable(QStringLiteral("QSQLITE"))) {
        m_lastError = QStringLiteral("SQLite-Treiber fehlt");
        return false;
    }
    QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connection);
    db.setDatabaseName(path);
    if (!db.open()) {
        m_lastError = db.lastError().text();
        return false;
    }
    // WAL: App und späterer Hintergrunddienst greifen gleichzeitig zu (ADR-007).
    exec(QStringLiteral("PRAGMA journal_mode = WAL"));
    exec(QStringLiteral("PRAGMA foreign_keys = ON"));
    if (!migrate())
        return false;

    m_marked.clear();
    QSqlQuery q(db);
    if (!q.exec(QStringLiteral("SELECT guid FROM bookmark"))) {
        m_lastError = q.lastError().text();
        return false;
    }
    while (q.next())
        m_marked.insert(q.value(0).toString());
    emit countChanged();
    return true;
}

bool BookmarkStore::migrate()
{
    QSqlQuery q(QSqlDatabase::database(m_connection));
    if (!q.exec(QStringLiteral("PRAGMA user_version")) || !q.next()) {
        m_lastError = q.lastError().text();
        return false;
    }
    const int version = q.value(0).toInt();
    if (version < 1) {
        // Spalten seen_* und *_for_utc sind für Änderungs- und Beginn-Meldungen (ADR-006, ADR-008).
        if (!exec(QStringLiteral(
                "CREATE TABLE IF NOT EXISTS bookmark ("
                " guid TEXT PRIMARY KEY,"
                " marked_at INTEGER NOT NULL,"
                " seen_title TEXT,"
                " seen_room_guid TEXT,"
                " seen_start_utc INTEGER,"
                " seen_state TEXT,"
                " reminded_for_utc INTEGER,"
                " start_notified_for_utc INTEGER)"))
            || !exec(QStringLiteral("PRAGMA user_version = 1")))
            return false;
    }
    if (version < 2) {
        // So viele Abrufe nacheinander fehlte die guid (ADR-008: Meldung erst beim zweiten).
        if (!exec(QStringLiteral("ALTER TABLE bookmark ADD COLUMN missing_count INTEGER NOT NULL DEFAULT 0"))
            || !exec(QStringLiteral("PRAGMA user_version = 2")))
            return false;
    }
    if (version < 3) {
        // Fortschritt unabhängig von der Markierung (Entwurf Abschnitt 10, ADR-005)
        if (!exec(QStringLiteral("CREATE TABLE IF NOT EXISTS progress ("
                                 " guid TEXT PRIMARY KEY,"
                                 " position_ms INTEGER NOT NULL DEFAULT 0,"
                                 " duration_ms INTEGER,"
                                 " watched_at INTEGER,"
                                 " last_watched_at INTEGER)"))
            || !exec(QStringLiteral("PRAGMA user_version = 3")))
            return false;
    }
    return true;
}

bool BookmarkStore::setMarked(const QString &guid, bool marked)
{
    if (guid.isEmpty() || marked == m_marked.contains(guid))
        return true;
    QSqlQuery q(QSqlDatabase::database(m_connection));
    if (marked) {
        q.prepare(QStringLiteral("INSERT OR IGNORE INTO bookmark (guid, marked_at) VALUES (?, ?)"));
        q.addBindValue(guid);
        q.addBindValue(QDateTime::currentMSecsSinceEpoch() / 1000);
    } else {
        // Der Fortschritt bleibt erhalten, er liegt später in einer eigenen Tabelle (ADR-004).
        q.prepare(QStringLiteral("DELETE FROM bookmark WHERE guid = ?"));
        q.addBindValue(guid);
    }
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    if (marked)
        m_marked.insert(guid);
    else
        m_marked.remove(guid);
    emit markedChanged(guid, marked);
    emit countChanged();
    return true;
}

bool BookmarkStore::toggle(const QString &guid)
{
    const bool target = !m_marked.contains(guid);
    setMarked(guid, target);
    return m_marked.contains(guid);
}

bool BookmarkStore::updateSeen(const QString &guid, const Seen &seen)
{
    if (!m_marked.contains(guid))
        return false;
    auto orNull = [](qint64 v) { return v >= 0 ? QVariant(v) : QVariant(QVariant::LongLong); };
    QSqlQuery q(QSqlDatabase::database(m_connection));
    q.prepare(QStringLiteral("UPDATE bookmark SET seen_title = ?, seen_room_guid = ?, seen_start_utc = ?, seen_state = ?,"
                             " missing_count = ?, reminded_for_utc = ?, start_notified_for_utc = ? WHERE guid = ?"));
    q.addBindValue(seen.title);
    q.addBindValue(seen.roomGuid);
    q.addBindValue(orNull(seen.startUtc));
    q.addBindValue(seen.state);
    q.addBindValue(seen.missingCount);
    q.addBindValue(orNull(seen.remindedForUtc));
    q.addBindValue(orNull(seen.startNotifiedForUtc));
    q.addBindValue(guid);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    return true;
}

namespace {
SeenState readSeen(const QSqlQuery &q, int first)
{
    auto num = [&q](int i) { return q.value(i).isNull() ? qint64(-1) : q.value(i).toLongLong(); };
    SeenState s;
    s.title = q.value(first).toString();
    s.roomGuid = q.value(first + 1).toString();
    s.startUtc = num(first + 2);
    s.state = q.value(first + 3).toString();
    s.missingCount = q.value(first + 4).toInt();
    s.remindedForUtc = num(first + 5);
    s.startNotifiedForUtc = num(first + 6);
    return s;
}
const char kSeenColumns[] = "seen_title, seen_room_guid, seen_start_utc, seen_state, missing_count,"
                            " reminded_for_utc, start_notified_for_utc";
} // namespace

bool BookmarkStore::seen(const QString &guid, Seen *out) const
{
    QSqlQuery q(QSqlDatabase::database(m_connection));
    q.prepare(QStringLiteral("SELECT %1 FROM bookmark WHERE guid = ?").arg(QLatin1String(kSeenColumns)));
    q.addBindValue(guid);
    if (!q.exec() || !q.next())
        return false;
    *out = readSeen(q, 0);
    return true;
}

QHash<QString, SeenState> BookmarkStore::states() const
{
    QHash<QString, SeenState> out;
    QSqlQuery q(QSqlDatabase::database(m_connection));
    if (!q.exec(QStringLiteral("SELECT guid, %1 FROM bookmark").arg(QLatin1String(kSeenColumns))))
        return out;
    while (q.next())
        out.insert(q.value(0).toString(), readSeen(q, 1));
    return out;
}

QHash<QString, ProgressEntry> BookmarkStore::progressAll() const
{
    QHash<QString, ProgressEntry> out;
    QSqlQuery q(QSqlDatabase::database(m_connection));
    if (!q.exec(QStringLiteral("SELECT guid, position_ms, duration_ms, watched_at, last_watched_at FROM progress")))
        return out;
    while (q.next()) {
        ProgressEntry e;
        e.positionMs = q.value(1).toLongLong();
        e.durationMs = q.value(2).toLongLong();
        e.watchedAt = q.value(3).toLongLong();
        e.lastWatchedAt = q.value(4).toLongLong();
        out.insert(q.value(0).toString(), e);
    }
    return out;
}

ProgressEntry BookmarkStore::progress(const QString &guid) const
{
    QSqlQuery q(QSqlDatabase::database(m_connection));
    q.prepare(QStringLiteral("SELECT position_ms, duration_ms, watched_at, last_watched_at FROM progress WHERE guid = ?"));
    q.addBindValue(guid);
    ProgressEntry e;
    if (q.exec() && q.next()) {
        e.positionMs = q.value(0).toLongLong();
        e.durationMs = q.value(1).toLongLong();
        e.watchedAt = q.value(2).toLongLong();
        e.lastWatchedAt = q.value(3).toLongLong();
    }
    return e;
}

bool BookmarkStore::writeProgress(const QString &guid, const ProgressEntry &e, bool notify)
{
    QSqlQuery q(QSqlDatabase::database(m_connection));
    q.prepare(QStringLiteral("INSERT OR REPLACE INTO progress (guid, position_ms, duration_ms, watched_at, last_watched_at)"
                             " VALUES (?, ?, ?, ?, ?)"));
    q.addBindValue(guid);
    q.addBindValue(e.positionMs);
    q.addBindValue(e.durationMs);
    q.addBindValue(e.watchedAt > 0 ? QVariant(e.watchedAt) : QVariant(QVariant::LongLong));
    q.addBindValue(e.lastWatchedAt);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    if (notify)
        emit progressChanged(guid, e);
    return true;
}

QVector<BackupEntry> BookmarkStore::backupEntries() const
{
    QHash<QString, BackupEntry> byGuid;
    QSqlQuery q(QSqlDatabase::database(m_connection));
    if (q.exec(QStringLiteral("SELECT guid, marked_at FROM bookmark"))) {
        while (q.next()) {
            BackupEntry &e = byGuid[q.value(0).toString()];
            e.guid = q.value(0).toString();
            e.markedAt = qMax<qint64>(1, q.value(1).toLongLong());
        }
    }
    const QHash<QString, ProgressEntry> progress = progressAll();
    for (auto it = progress.constBegin(); it != progress.constEnd(); ++it) {
        if (!it.value().isValid())
            continue;
        BackupEntry &e = byGuid[it.key()];
        e.guid = it.key();
        e.progress = it.value();
    }
    QStringList guids = byGuid.keys();
    guids.sort();
    QVector<BackupEntry> out;
    for (const QString &g : guids)
        out.append(byGuid.value(g));
    return out;
}

BookmarkStore::ImportResult BookmarkStore::importBackup(const QVector<BackupEntry> &entries,
                                                        const QSet<QString> &knownGuids)
{
    ImportResult r;
    QSqlDatabase db = QSqlDatabase::database(m_connection);
    if (!db.isOpen() || !db.transaction()) {
        m_lastError = db.lastError().text();
        return r;
    }
    QStringList newMarks;
    QHash<QString, ProgressEntry> changed;
    const QHash<QString, ProgressEntry> before = progressAll();
    bool ok = true;
    for (const BackupEntry &e : entries) {
        if (e.markedAt > 0) {
            QSqlQuery q(db);
            if (!knownGuids.contains(e.guid)) {
                if (!m_marked.contains(e.guid))
                    ++r.skippedMarks;
            } else if (!m_marked.contains(e.guid)) {
                q.prepare(QStringLiteral("INSERT OR IGNORE INTO bookmark (guid, marked_at) VALUES (?, ?)"));
                q.addBindValue(e.guid);
                q.addBindValue(e.markedAt);
                ok = q.exec();
                if (ok && !newMarks.contains(e.guid))
                    newMarks << e.guid;
            } else {
                // schon markiert: das frühere Datum behalten
                q.prepare(QStringLiteral("UPDATE bookmark SET marked_at = ? WHERE guid = ? AND marked_at > ?"));
                q.addBindValue(e.markedAt);
                q.addBindValue(e.guid);
                q.addBindValue(e.markedAt);
                ok = q.exec();
            }
            if (!ok) {
                m_lastError = q.lastError().text();
                break;
            }
        }
        if (e.progress.isValid()) {
            const ProgressEntry local = changed.contains(e.guid) ? changed.value(e.guid) : before.value(e.guid);
            const ProgressEntry merged = Backup::mergeProgress(local, e.progress);
            if (merged.positionMs != local.positionMs || merged.durationMs != local.durationMs
                || merged.watchedAt != local.watchedAt || merged.lastWatchedAt != local.lastWatchedAt) {
                if (!writeProgress(e.guid, merged, false)) {
                    ok = false;
                    break;
                }
                changed.insert(e.guid, merged);
            }
        }
    }
    if (!ok || !db.commit()) {
        if (ok)
            m_lastError = db.lastError().text();
        db.rollback();
        return r;
    }
    r.ok = true;
    r.newMarks = newMarks.size();
    r.progressChanged = changed.size();
    for (const QString &guid : newMarks) {
        m_marked.insert(guid);
        emit markedChanged(guid, true);
    }
    if (!newMarks.isEmpty())
        emit countChanged();
    for (auto it = changed.constBegin(); it != changed.constEnd(); ++it)
        emit progressChanged(it.key(), it.value());
    return r;
}

void BookmarkStore::saveProgress(const QString &guid, double positionMs, double durationMs)
{
    if (guid.isEmpty())
        return;
    const qint64 now = QDateTime::currentMSecsSinceEpoch() / 1000;
    writeProgress(guid, Progress::update(progress(guid), qint64(positionMs), qint64(durationMs), now, m_threshold));
}

double BookmarkStore::resumePosition(const QString &guid) const
{
    return double(Progress::resumePosition(progress(guid), m_threshold));
}

void BookmarkStore::setWatched(const QString &guid, bool watched)
{
    ProgressEntry e = progress(guid);
    e.watchedAt = watched ? QDateTime::currentMSecsSinceEpoch() / 1000 : 0;
    if (watched)
        e.positionMs = e.durationMs;   // von Hand gesehen: nicht als „erneut angefangen“ zählen
    if (!watched && e.durationMs > 0 && e.positionMs * 100.0 >= e.durationMs * m_threshold)
        e.positionMs = 0; // sonst gälte es beim nächsten Speichern sofort wieder als gesehen
    writeProgress(guid, e);
}

void BookmarkStore::resetProgress(const QString &guid)
{
    QSqlQuery q(QSqlDatabase::database(m_connection));
    q.prepare(QStringLiteral("DELETE FROM progress WHERE guid = ?"));
    q.addBindValue(guid);
    if (q.exec())
        emit progressChanged(guid, ProgressEntry());
}

void BookmarkStore::setWatchedThreshold(double percent)
{
    percent = qBound(80.0, percent, 100.0);
    if (qFuzzyCompare(percent, m_threshold))
        return;
    m_threshold = percent;
    emit watchedThresholdChanged();
}
