// SPDX-License-Identifier: GPL-3.0-or-later
#include "exchange.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <QUuid>

const char *const Exchange::KindList = "list";
const char *const Exchange::KindBackup = "backup";

namespace {
const char *const FormatName = "chaosfish";
const char *const OldFormatName = "chaosfish-backup";

QJsonValue isoOrNull(qint64 secs)
{
    if (secs <= 0)
        return QJsonValue(QJsonValue::Null);
    return QDateTime::fromMSecsSinceEpoch(secs * 1000, Qt::UTC).toString(Qt::ISODate);
}

qint64 secsFromIso(const QJsonValue &v, qint64 fallback = 0)
{
    if (!v.isString())
        return fallback;
    const QDateTime dt = QDateTime::fromString(v.toString(), Qt::ISODate);
    return dt.isValid() ? dt.toMSecsSinceEpoch() / 1000 : fallback;
}

qint64 ms(const QJsonObject &o, const char *key)
{
    return qMax<qint64>(0, qint64(o.value(QLatin1String(key)).toDouble()));
}

bool fail(QString *error, const QString &message)
{
    if (error)
        *error = message;
    return false;
}

QJsonObject progressJson(const ProgressEntry &p)
{
    QJsonObject o;
    o.insert(QStringLiteral("position_ms"), double(p.positionMs));
    o.insert(QStringLiteral("duration_ms"), double(p.durationMs));
    o.insert(QStringLiteral("watched_at"), isoOrNull(p.watchedAt));
    o.insert(QStringLiteral("last_watched_at"), isoOrNull(p.lastWatchedAt));
    return o;
}

ProgressEntry progressFrom(const QJsonObject &o)
{
    ProgressEntry p;
    p.positionMs = ms(o, "position_ms");
    p.durationMs = ms(o, "duration_ms");
    p.watchedAt = qMax<qint64>(0, secsFromIso(o.value(QStringLiteral("watched_at"))));
    p.lastWatchedAt = qMax<qint64>(0, secsFromIso(o.value(QStringLiteral("last_watched_at"))));
    return p;
}

// Version 1 (ADR-010): eine flache Liste; Markierungen kommen auf die Standardliste.
bool parseV1(const QJsonObject &root, ExchangeFile *file, QString *error)
{
    const QJsonValue sessions = root.value(QStringLiteral("sessions"));
    if (!sessions.isArray())
        return fail(error, QCoreApplication::translate("Exchange", "Backup without sessions"));
    ExchangeFile out;
    out.kind = QString::fromLatin1(Exchange::KindBackup);
    out.version = 1;
    out.exportedAt = qMax<qint64>(0, secsFromIso(root.value(QStringLiteral("exported_at"))));
    const QString conference = root.value(QStringLiteral("conference")).toString();
    ExchangeList standard;
    QSet<QString> seen;
    for (const QJsonValue &v : sessions.toArray()) {
        const QJsonObject o = v.toObject();
        ExchangeSession s;
        s.guid = o.value(QStringLiteral("guid")).toString();
        if (s.guid.isEmpty() || seen.contains(s.guid))
            continue;
        seen.insert(s.guid);
        s.conference = conference;
        s.title = o.value(QStringLiteral("title")).toString();
        s.progress = progressFrom(o);
        const qint64 markedAt = qMax<qint64>(0, secsFromIso(o.value(QStringLiteral("marked_at"))));
        if (markedAt > 0) {
            ExchangeEntry e;
            e.guid = s.guid;
            e.addedAt = markedAt;
            standard.entries << e;
        }
        out.sessions << s;
    }
    out.lists << standard;
    *file = out;
    return true;
}
} // namespace

const ExchangeSession *ExchangeFile::session(const QString &guid) const
{
    for (const ExchangeSession &s : sessions) {
        if (s.guid == guid)
            return &s;
    }
    return nullptr;
}

int ExchangeFile::progressCount() const
{
    int n = 0;
    for (const ExchangeSession &s : sessions)
        n += s.progress.isValid() ? 1 : 0;
    return n;
}

QByteArray Exchange::toJson(const ExchangeFile &file)
{
    QJsonArray lists;
    for (const ExchangeList &l : file.lists) {
        QJsonArray entries;
        for (const ExchangeEntry &e : l.entries) {
            QJsonObject o;
            o.insert(QStringLiteral("guid"), e.guid);
            o.insert(QStringLiteral("added_at"), isoOrNull(e.addedAt));
            entries.append(o);
        }
        QJsonObject o;
        o.insert(QStringLiteral("id"), l.id);
        o.insert(QStringLiteral("name"), l.name);
        o.insert(QStringLiteral("created_at"), isoOrNull(l.createdAt));
        if (l.isDefault)
            o.insert(QStringLiteral("default"), true);
        o.insert(QStringLiteral("sessions"), entries);
        lists.append(o);
    }
    QJsonArray sessions;
    for (const ExchangeSession &s : file.sessions) {
        QJsonObject o;
        o.insert(QStringLiteral("guid"), s.guid);
        if (!s.conference.isEmpty())
            o.insert(QStringLiteral("conference"), s.conference);
        if (!s.title.isEmpty())
            o.insert(QStringLiteral("title"), s.title);
        if (s.startUtc >= 0)
            o.insert(QStringLiteral("start"), QDateTime::fromMSecsSinceEpoch(s.startUtc * 1000, Qt::UTC).toString(Qt::ISODate));
        if (s.progress.isValid() || s.progress.lastWatchedAt > 0)
            o.insert(QStringLiteral("progress"), progressJson(s.progress));
        sessions.append(o);
    }
    QJsonObject root;
    root.insert(QStringLiteral("format"), QString::fromLatin1(FormatName));
    root.insert(QStringLiteral("version"), Version);
    root.insert(QStringLiteral("kind"), file.kind.isEmpty() ? QString::fromLatin1(KindList) : file.kind);
    root.insert(QStringLiteral("exported_at"), isoOrNull(file.exportedAt));
    root.insert(QStringLiteral("lists"), lists);
    root.insert(QStringLiteral("sessions"), sessions);
    return QJsonDocument(root).toJson(QJsonDocument::Indented);
}

bool Exchange::parse(const QByteArray &json, ExchangeFile *file, QString *error)
{
    QJsonParseError pe;
    const QJsonDocument doc = QJsonDocument::fromJson(json, &pe);
    if (pe.error != QJsonParseError::NoError || !doc.isObject())
        return fail(error, QCoreApplication::translate("Exchange", "Not a valid JSON file"));
    const QJsonObject root = doc.object();
    const QString format = root.value(QStringLiteral("format")).toString();
    const int version = root.value(QStringLiteral("version")).toInt();
    if (format == QLatin1String(OldFormatName)) {
        if (version != 1)
            return fail(error, QCoreApplication::translate("Exchange", "File from a newer Chaosfish version (format %1)").arg(version));
        return parseV1(root, file, error);
    }
    if (format != QLatin1String(FormatName))
        return fail(error, QCoreApplication::translate("Exchange", "Not a Chaosfish file"));
    if (version < 2 || version > Version)
        return fail(error, QCoreApplication::translate("Exchange", "File from a newer Chaosfish version (format %1)").arg(version));
    const QJsonValue lists = root.value(QStringLiteral("lists"));
    const QJsonValue sessions = root.value(QStringLiteral("sessions"));
    if (!lists.isArray() || !sessions.isArray())
        return fail(error, QCoreApplication::translate("Exchange", "File without lists"));

    ExchangeFile out;
    out.version = version;
    out.kind = root.value(QStringLiteral("kind")).toString();
    if (out.kind != QLatin1String(KindBackup))
        out.kind = QString::fromLatin1(KindList);
    out.exportedAt = qMax<qint64>(0, secsFromIso(root.value(QStringLiteral("exported_at"))));
    QSet<QString> listIds;
    for (const QJsonValue &v : lists.toArray()) {
        const QJsonObject o = v.toObject();
        ExchangeList l;
        l.id = o.value(QStringLiteral("id")).toString();
        if (l.id.isEmpty() || listIds.contains(l.id))
            continue;
        listIds.insert(l.id);
        l.name = o.value(QStringLiteral("name")).toString().trimmed();
        if (l.name.isEmpty())
            l.name = QStringLiteral("Liste");
        l.createdAt = qMax<qint64>(0, secsFromIso(o.value(QStringLiteral("created_at"))));
        l.isDefault = out.kind == QLatin1String(KindBackup) && o.value(QStringLiteral("default")).toBool();
        QSet<QString> guids;
        for (const QJsonValue &ev : o.value(QStringLiteral("sessions")).toArray()) {
            const QJsonObject eo = ev.toObject();
            ExchangeEntry e;
            e.guid = eo.value(QStringLiteral("guid")).toString();
            if (e.guid.isEmpty() || guids.contains(e.guid))
                continue;
            guids.insert(e.guid);
            e.addedAt = qMax<qint64>(0, secsFromIso(eo.value(QStringLiteral("added_at"))));
            l.entries << e;
        }
        out.lists << l;
    }
    QSet<QString> seen;
    for (const QJsonValue &v : sessions.toArray()) {
        const QJsonObject o = v.toObject();
        ExchangeSession s;
        s.guid = o.value(QStringLiteral("guid")).toString();
        if (s.guid.isEmpty() || seen.contains(s.guid))
            continue;
        seen.insert(s.guid);
        s.conference = o.value(QStringLiteral("conference")).toString();
        s.title = o.value(QStringLiteral("title")).toString();
        s.startUtc = secsFromIso(o.value(QStringLiteral("start")), -1);
        if (o.value(QStringLiteral("progress")).isObject())
            s.progress = progressFrom(o.value(QStringLiteral("progress")).toObject());
        out.sessions << s;
    }
    *file = out;
    return true;
}

namespace {
// Vermerk „gesehen“ und Dauer von beiden Seiten zusammenführen
ProgressEntry keepMarks(ProgressEntry winner, const ProgressEntry &other)
{
    if (winner.watchedAt <= 0)
        winner.watchedAt = other.watchedAt;
    else if (other.watchedAt > 0)
        winner.watchedAt = qMin(winner.watchedAt, other.watchedAt);   // erstes Ansehen zählt
    if (winner.durationMs <= 0)
        winner.durationMs = other.durationMs;
    return winner;
}

// Position vergleichbar machen: Anteil, wenn beide eine Dauer haben, sonst Millisekunden
bool aheadOf(const ProgressEntry &a, const ProgressEntry &b)
{
    if (a.durationMs > 0 && b.durationMs > 0)
        return double(a.positionMs) / a.durationMs > double(b.positionMs) / b.durationMs;
    return a.positionMs > b.positionMs;
}
} // namespace

ProgressEntry Exchange::furthest(const ProgressEntry &local, const ProgressEntry &incoming)
{
    if (!incoming.isValid())
        return local;
    if (!local.isValid())
        return keepMarks(incoming, local);
    const bool localSeen = local.watchedAt > 0;
    const bool incomingSeen = incoming.watchedAt > 0;
    bool takeIncoming;
    if (localSeen != incomingSeen)
        takeIncoming = incomingSeen;
    else
        takeIncoming = aheadOf(incoming, local);
    return takeIncoming ? keepMarks(incoming, local) : keepMarks(local, incoming);
}

ProgressEntry Exchange::fromFile(const ProgressEntry &local, const ProgressEntry &incoming)
{
    if (!incoming.isValid())
        return local;
    return keepMarks(incoming, local);
}

bool Exchange::sameProgress(const ProgressEntry &a, const ProgressEntry &b)
{
    return a.positionMs == b.positionMs && a.durationMs == b.durationMs && a.watchedAt == b.watchedAt
           && a.lastWatchedAt == b.lastWatchedAt;
}

bool Exchange::differs(const ProgressEntry &local, const ProgressEntry &incoming)
{
    if (!incoming.isValid())
        return false;
    if (!local.isValid())
        return true;
    return local.positionMs != incoming.positionMs || (local.watchedAt > 0) != (incoming.watchedAt > 0);
}

QString Exchange::newId()
{
    QString id = QUuid::createUuid().toString();   // Qt 5.6: noch ohne WithoutBraces
    if (id.startsWith(QLatin1Char('{')) && id.endsWith(QLatin1Char('}')))
        id = id.mid(1, id.size() - 2);
    return id;
}

QString Exchange::fileSafeName(const QString &name)
{
    QString out;
    bool dash = false;
    for (const QChar c : name.toLower()) {
        if (c.isLetterOrNumber()) {
            out += c;
            dash = false;
        } else if (!dash && !out.isEmpty()) {
            out += QLatin1Char('-');
            dash = true;
        }
        if (out.size() >= 40)
            break;
    }
    while (out.endsWith(QLatin1Char('-')))
        out.chop(1);
    return out.isEmpty() ? QStringLiteral("liste") : out;
}
