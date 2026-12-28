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
