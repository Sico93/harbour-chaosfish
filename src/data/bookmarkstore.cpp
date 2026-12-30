// SPDX-License-Identifier: GPL-3.0-or-later
#include "bookmarkstore.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>
#include <QVariantMap>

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

    if (!loadLists())
        return false;
    emit countChanged();
    emit listsChanged();
    return true;
}

bool BookmarkStore::loadLists()
{
    QSqlDatabase db = QSqlDatabase::database(m_connection);
    // Invariante: bookmark genau für guids auf mindestens einer Liste (ADR-015)
    if (!exec(QStringLiteral("DELETE FROM bookmark WHERE guid NOT IN (SELECT guid FROM list_entry)"))
        || !exec(QStringLiteral("INSERT OR IGNORE INTO bookmark (guid, marked_at)"
                                " SELECT guid, MIN(added_at) FROM list_entry GROUP BY guid")))
        return false;
    m_lists.clear();
    m_entries.clear();
    m_marked.clear();
    QSqlQuery q(db);
    if (!q.exec(QStringLiteral("SELECT id, name, created_at, is_default FROM list ORDER BY position, created_at"))) {
        m_lastError = q.lastError().text();
        return false;
    }
    while (q.next()) {
        ListInfo l;
        l.id = q.value(0).toString();
        l.name = q.value(1).toString();
        l.createdAt = q.value(2).toLongLong();
        l.isDefault = q.value(3).toInt() != 0;
        m_lists << l;
        m_entries.insert(l.id, QSet<QString>());
    }
    if (!q.exec(QStringLiteral("SELECT list_id, guid FROM list_entry"))) {
        m_lastError = q.lastError().text();
        return false;
    }
    while (q.next()) {
        m_entries[q.value(0).toString()].insert(q.value(1).toString());
        m_marked.insert(q.value(1).toString());
    }
    ++m_listsRevision;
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
    if (version < 4) {
        // Mehrere Listen (ADR-015): alles in einer Transaktion, sonst entstünde nach einem
        // Abbruch beim nächsten Start eine zweite Standardliste.
        QSqlDatabase db = QSqlDatabase::database(m_connection);
        if (!db.transaction()) {
            m_lastError = db.lastError().text();
            return false;
        }
        QSqlQuery ins(db);
        bool ok = exec(QStringLiteral("CREATE TABLE IF NOT EXISTS list ("
                                      " id TEXT PRIMARY KEY,"
                                      " name TEXT NOT NULL,"
                                      " created_at INTEGER NOT NULL,"
                                      " position INTEGER NOT NULL DEFAULT 0,"
                                      " is_default INTEGER NOT NULL DEFAULT 0)"))
                  && exec(QStringLiteral("CREATE TABLE IF NOT EXISTS list_entry ("
                                         " list_id TEXT NOT NULL REFERENCES list(id) ON DELETE CASCADE,"
                                         " guid TEXT NOT NULL,"
                                         " added_at INTEGER NOT NULL,"
                                         " PRIMARY KEY (list_id, guid))"));
        const QString id = Exchange::newId();
        if (ok) {
            ins.prepare(QStringLiteral("INSERT INTO list (id, name, created_at, position, is_default) VALUES (?, ?, ?, 0, 1)"));
            ins.addBindValue(id);
            // Name in der eingestellten Sprache; main.cpp lädt die Übersetzung vor dem Öffnen
            ins.addBindValue(QCoreApplication::translate("BookmarkStore", "My watchlist"));
            ins.addBindValue(QDateTime::currentMSecsSinceEpoch() / 1000);
            ok = ins.exec();
            if (!ok)
                m_lastError = ins.lastError().text();
        }
        if (ok) {
            ins.prepare(QStringLiteral("INSERT INTO list_entry (list_id, guid, added_at) SELECT ?, guid, marked_at FROM bookmark"));
            ins.addBindValue(id);
            ok = ins.exec();
            if (!ok)
                m_lastError = ins.lastError().text();
        }
        ok = ok && exec(QStringLiteral("PRAGMA user_version = 4"));
        if (!ok || !db.commit()) {
            if (ok)
                m_lastError = db.lastError().text();
            db.rollback();
            return false;
        }
    }
    return true;
}

bool BookmarkStore::setMarked(const QString &guid, bool marked)
{
    if (guid.isEmpty() || marked == m_marked.contains(guid))
        return true;
    if (marked)
        return setOnList(guid, defaultListId(), true);
    QSqlDatabase db = QSqlDatabase::database(m_connection);
    if (!db.transaction()) {
        m_lastError = db.lastError().text();
        return false;
    }
    QHash<QString, bool> changed;
    bool ok = true;
    for (const ListInfo &l : m_lists) {
        if (ok && m_entries.value(l.id).contains(guid))
            ok = writeEntry(l.id, guid, false, 0, &changed);
    }
    if (!ok || !db.commit()) {
        db.rollback();
        loadLists();
        return false;
    }
    finishChanges(changed);
    return true;
}

bool BookmarkStore::toggle(const QString &guid)
{
    const bool target = !m_marked.contains(guid);
    setMarked(guid, target);
    return m_marked.contains(guid);
}

QString BookmarkStore::starTapped(const QString &guid)
{
    const QString standard = defaultListId();
    if (!m_marked.contains(guid)) {
        setOnList(guid, standard, true);
        return QStringLiteral("added");
    }
    if (!isOnList(guid, standard))
        return QStringLiteral("choose");
    setOnList(guid, standard, false);
    return m_marked.contains(guid) ? QStringLiteral("choose") : QStringLiteral("removed");
}

int BookmarkStore::listIndex(const QString &listId) const
{
    for (int i = 0; i < m_lists.size(); ++i) {
        if (m_lists.at(i).id == listId)
            return i;
    }
    return -1;
}

bool BookmarkStore::onAnyList(const QString &guid) const
{
    for (auto it = m_entries.constBegin(); it != m_entries.constEnd(); ++it) {
        if (it.value().contains(guid))
            return true;
    }
    return false;
}

QVariantList BookmarkStore::listModel() const
{
    QVariantList out;
    for (const ListInfo &l : m_lists) {
        QVariantMap m;
        m.insert(QStringLiteral("id"), l.id);
        m.insert(QStringLiteral("name"), l.name);
        m.insert(QStringLiteral("count"), m_entries.value(l.id).size());
        m.insert(QStringLiteral("isDefault"), l.isDefault);
        out << m;
    }
    return out;
}

QString BookmarkStore::defaultListId() const
{
    for (const ListInfo &l : m_lists) {
        if (l.isDefault)
            return l.id;
    }
    return m_lists.isEmpty() ? QString() : m_lists.first().id;
}

QString BookmarkStore::listName(const QString &listId) const
{
    const int i = listIndex(listId);
    return i >= 0 ? m_lists.at(i).name : QString();
}

QString BookmarkStore::createList(const QString &name)
{
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty())
        return QString();
    const QString id = Exchange::newId();
    QSqlQuery q(QSqlDatabase::database(m_connection));
    q.prepare(QStringLiteral("INSERT INTO list (id, name, created_at, position, is_default)"
                             " VALUES (?, ?, ?, (SELECT COALESCE(MAX(position), 0) + 1 FROM list), 0)"));
    q.addBindValue(id);
    q.addBindValue(trimmed);
    q.addBindValue(QDateTime::currentMSecsSinceEpoch() / 1000);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return QString();
    }
    loadLists();
    emit listsChanged();
    return id;
}

bool BookmarkStore::renameList(const QString &listId, const QString &name)
{
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty() || listIndex(listId) < 0)
        return false;
    QSqlQuery q(QSqlDatabase::database(m_connection));
    q.prepare(QStringLiteral("UPDATE list SET name = ? WHERE id = ?"));
    q.addBindValue(trimmed);
    q.addBindValue(listId);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    m_lists[listIndex(listId)].name = trimmed;
    ++m_listsRevision;
    emit listsChanged();
    return true;
}

bool BookmarkStore::setDefaultList(const QString &listId)
{
    if (listIndex(listId) < 0)
        return false;
    QSqlQuery q(QSqlDatabase::database(m_connection));
    q.prepare(QStringLiteral("UPDATE list SET is_default = (id = ?)"));
    q.addBindValue(listId);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    for (ListInfo &l : m_lists)
        l.isDefault = l.id == listId;
    ++m_listsRevision;
    emit listsChanged();
    return true;
}

bool BookmarkStore::deleteList(const QString &listId)
{
    const int i = listIndex(listId);
    if (i < 0 || m_lists.at(i).isDefault)
        return false;
    QSqlDatabase db = QSqlDatabase::database(m_connection);
    if (!db.transaction()) {
        m_lastError = db.lastError().text();
        return false;
    }
    QHash<QString, bool> changed;
    bool ok = true;
    for (const QString &guid : m_entries.value(listId)) {
        if (ok)
            ok = writeEntry(listId, guid, false, 0, &changed);
    }
    QSqlQuery q(db);
    if (ok) {
        q.prepare(QStringLiteral("DELETE FROM list WHERE id = ?"));
        q.addBindValue(listId);
        ok = q.exec();
        if (!ok)
            m_lastError = q.lastError().text();
    }
    if (!ok || !db.commit()) {
        db.rollback();
        loadLists();
        return false;
    }
    m_lists.remove(i);
    m_entries.remove(listId);
    finishChanges(changed);
    return true;
}

QStringList BookmarkStore::listsOf(const QString &guid) const
{
    QStringList out;
    for (const ListInfo &l : m_lists) {
        if (m_entries.value(l.id).contains(guid))
            out << l.id;
    }
    return out;
}

bool BookmarkStore::isOnList(const QString &guid, const QString &listId) const
{
    return m_entries.value(listId).contains(guid);
}

bool BookmarkStore::setOnList(const QString &guid, const QString &listId, bool on)
{
    if (guid.isEmpty() || listIndex(listId) < 0)
        return false;
    if (on == isOnList(guid, listId))
        return true;
    QSqlDatabase db = QSqlDatabase::database(m_connection);
    if (!db.transaction()) {
        m_lastError = db.lastError().text();
        return false;
    }
    QHash<QString, bool> changed;
    if (!writeEntry(listId, guid, on, QDateTime::currentMSecsSinceEpoch() / 1000, &changed) || !db.commit()) {
        db.rollback();
        loadLists();
        return false;
    }
    finishChanges(changed);
    return true;
}

bool BookmarkStore::writeEntry(const QString &listId, const QString &guid, bool on, qint64 addedAt,
                               QHash<QString, bool> *changed)
{
    QSqlDatabase db = QSqlDatabase::database(m_connection);
    QSqlQuery q(db);
    const bool wasMarked = m_marked.contains(guid);
    if (on) {
        q.prepare(QStringLiteral("INSERT OR IGNORE INTO list_entry (list_id, guid, added_at) VALUES (?, ?, ?)"));
        q.addBindValue(listId);
        q.addBindValue(guid);
        q.addBindValue(addedAt);
    } else {
        q.prepare(QStringLiteral("DELETE FROM list_entry WHERE list_id = ? AND guid = ?"));
        q.addBindValue(listId);
        q.addBindValue(guid);
    }
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    if (on)
        m_entries[listId].insert(guid);
    else
        m_entries[listId].remove(guid);
    const bool nowMarked = on || onAnyList(guid);
    if (nowMarked == wasMarked) {
        if (on) {
            // schon markiert: das frühere Datum behalten
            q.prepare(QStringLiteral("UPDATE bookmark SET marked_at = ? WHERE guid = ? AND marked_at > ?"));
            q.addBindValue(addedAt);
            q.addBindValue(guid);
            q.addBindValue(addedAt);
            q.exec();
        }
        return true;
    }
    if (nowMarked) {
        q.prepare(QStringLiteral("INSERT OR IGNORE INTO bookmark (guid, marked_at) VALUES (?, ?)"));
        q.addBindValue(guid);
        q.addBindValue(addedAt);
    } else {
        // Der Fortschritt bleibt, er liegt in der Tabelle progress (ADR-004).
        q.prepare(QStringLiteral("DELETE FROM bookmark WHERE guid = ?"));
        q.addBindValue(guid);
    }
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    if (nowMarked)
        m_marked.insert(guid);
    else
        m_marked.remove(guid);
    // Wechselt eine guid in einem Vorgang hin und zurück, hebt sich das auf.
    if (changed->contains(guid) && changed->value(guid) != nowMarked)
        changed->remove(guid);
    else
        changed->insert(guid, nowMarked);
    return true;
}

void BookmarkStore::finishChanges(const QHash<QString, bool> &changed)
{
    ++m_listsRevision;
    emit listsChanged();
    for (auto it = changed.constBegin(); it != changed.constEnd(); ++it)
        emit markedChanged(it.key(), it.value());
    if (!changed.isEmpty())
        emit countChanged();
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

ExchangeFile BookmarkStore::exportLists(const QStringList &listIds, bool withProgress, const QString &conference) const
{
    ExchangeFile f;
    f.kind = QString::fromLatin1(Exchange::KindList);
    f.exportedAt = QDateTime::currentMSecsSinceEpoch() / 1000;
    QSqlQuery q(QSqlDatabase::database(m_connection));
    QStringList guids;
    for (const ListInfo &l : m_lists) {
        if (!listIds.contains(l.id))
            continue;
        ExchangeList out;
        out.id = l.id;
        out.name = l.name;
        out.createdAt = l.createdAt;
        out.isDefault = false;   // nur die Sicherung vermerkt die Standardliste
        q.prepare(QStringLiteral("SELECT guid, added_at FROM list_entry WHERE list_id = ? ORDER BY added_at, guid"));
        q.addBindValue(l.id);
        if (q.exec()) {
            while (q.next()) {
                ExchangeEntry e;
                e.guid = q.value(0).toString();
                e.addedAt = q.value(1).toLongLong();
                out.entries << e;
                if (!guids.contains(e.guid))
                    guids << e.guid;
            }
        }
        f.lists << out;
    }
    const QHash<QString, SeenState> seenStates = states();
    const QHash<QString, ProgressEntry> progress = withProgress ? progressAll() : QHash<QString, ProgressEntry>();
    for (const QString &guid : guids) {
        ExchangeSession s;
        s.guid = guid;
        s.conference = conference;
        const SeenState seen = seenStates.value(guid);
        s.title = seen.title;
        s.startUtc = seen.startUtc;
        if (withProgress)
            s.progress = progress.value(guid);
        f.sessions << s;
    }
    return f;
}

ExchangeFile BookmarkStore::exportBackup(const QString &conference) const
{
    QStringList all;
    for (const ListInfo &l : m_lists)
        all << l.id;
    ExchangeFile f = exportLists(all, true, conference);
    f.kind = QString::fromLatin1(Exchange::KindBackup);
    for (ExchangeList &l : f.lists)
        l.isDefault = l.id == defaultListId();
    // Auch Fortschritt von Sessions, die auf keiner Liste stehen
    const QHash<QString, ProgressEntry> progress = progressAll();
    QStringList extra;
    for (auto it = progress.constBegin(); it != progress.constEnd(); ++it) {
        if (it.value().isValid() && !m_marked.contains(it.key()))
            extra << it.key();
    }
    extra.sort();
    for (const QString &guid : extra) {
        ExchangeSession s;
        s.guid = guid;
        s.conference = conference;
        s.progress = progress.value(guid);
        f.sessions << s;
    }
    return f;
}

BookmarkStore::ImportResult BookmarkStore::importExchange(const ExchangeFile &file, const ImportOptions &options)
{
    ImportResult r;
    QSqlDatabase db = QSqlDatabase::database(m_connection);
    if (!db.isOpen() || !db.transaction()) {
        m_lastError = db.lastError().text();
        return r;
    }
    const QSet<QString> markedBefore = m_marked;
    QHash<QString, bool> changed;
    bool ok = true;
    const qint64 now = QDateTime::currentMSecsSinceEpoch() / 1000;
    QSqlQuery q(db);
    int position = m_lists.size();

    for (const ExchangeList &l : file.lists) {
        if (!ok)
            break;
        // Ohne id (Version 1) oder Standardliste einer Sicherung von einem anderen Gerät:
        // in die eigene Standardliste
        QString target = l.id;
        if (target.isEmpty() || (l.isDefault && listIndex(target) < 0))
            target = defaultListId();
        const bool exists = listIndex(target) >= 0;
        int action = exists ? options.listActions.value(target, Merge) : Merge;
        if (!exists || action == Copy) {
            if (exists)
                target = Exchange::newId();
            const QString name = action == Copy && exists ? QStringLiteral("%1 (Kopie)").arg(l.name) : l.name;
            q.prepare(QStringLiteral("INSERT INTO list (id, name, created_at, position, is_default) VALUES (?, ?, ?, ?, 0)"));
            q.addBindValue(target);
            q.addBindValue(name);
            q.addBindValue(l.createdAt > 0 ? l.createdAt : now);
            q.addBindValue(++position);
            ok = q.exec();
            if (!ok) {
                m_lastError = q.lastError().text();
                break;
            }
            ListInfo info;
            info.id = target;
            info.name = name;
            info.createdAt = l.createdAt > 0 ? l.createdAt : now;
            m_lists << info;
            m_entries.insert(target, QSet<QString>());
            ++r.newLists;
            action = Merge;
        }
        QSet<QString> incoming;
        for (const ExchangeEntry &e : l.entries) {
            incoming.insert(e.guid);
            if (ok && !m_entries.value(target).contains(e.guid))
                ok = writeEntry(target, e.guid, true, e.addedAt > 0 ? e.addedAt : now, &changed);
        }
        if (action == Replace) {
            const QSet<QString> current = m_entries.value(target);
            for (const QString &guid : current) {
                if (ok && !incoming.contains(guid))
                    ok = writeEntry(target, guid, false, 0, &changed);
            }
        }
    }

    // Neu markierte Sessions, die nicht im Fahrplan stehen: Vergleichsstand aus der Datei,
    // als IMPORTED, damit keine Änderungsmeldung kommt, auch nicht beim Auftauchen (ADR-015).
    for (auto it = changed.constBegin(); ok && it != changed.constEnd(); ++it) {
        if (!it.value()) {
            ++r.lostMarks;
            continue;
        }
        if (markedBefore.contains(it.key()))
            continue;
        ++r.newMarks;
        if (options.knownGuids.contains(it.key()))
            continue;
        ++r.notInSchedule;
        const ExchangeSession *s = file.session(it.key());
        SeenState seen;
        seen.title = s && !s->title.isEmpty() ? s->title : it.key();
        seen.startUtc = s ? s->startUtc : -1;
        seen.state = QStringLiteral("IMPORTED");
        ok = updateSeen(it.key(), seen);
    }

    QHash<QString, ProgressEntry> updated;
    if (ok) {
        const QHash<QString, ProgressEntry> before = progressAll();
        for (const ExchangeSession &s : file.sessions) {
            if (!s.progress.isValid())
                continue;
            const ProgressEntry local = before.value(s.guid);
            ProgressEntry merged;
            if (options.progressMode == FromFile)
                merged = Exchange::fromFile(local, s.progress);
            else if (options.progressMode == Single)   // gewählt: Datei oder unverändert lokal
                merged = options.takeFromFile.contains(s.guid) ? Exchange::fromFile(local, s.progress) : local;
            else
                merged = Exchange::furthest(local, s.progress);
            if (Exchange::sameProgress(merged, local))
                continue;
            if (!writeProgress(s.guid, merged, false)) {
                ok = false;
                break;
            }
            updated.insert(s.guid, merged);
        }
    }

    if (!ok || !db.commit()) {
        if (ok)
            m_lastError = db.lastError().text();
        db.rollback();
        loadLists();
        return r;
    }
    r.ok = true;
    r.progressChanged = updated.size();
    finishChanges(changed);
    for (auto it = updated.constBegin(); it != updated.constEnd(); ++it)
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
