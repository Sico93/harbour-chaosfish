// SPDX-License-Identifier: GPL-3.0-or-later
#include "backup.h"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace {
const char *const FormatName = "chaosfish-backup";

QJsonValue isoOrNull(qint64 secs)
{
    if (secs <= 0)
        return QJsonValue(QJsonValue::Null);
    return QDateTime::fromMSecsSinceEpoch(secs * 1000, Qt::UTC).toString(Qt::ISODate);
}

qint64 secsFromIso(const QJsonValue &v)
{
    if (!v.isString())
        return 0;
    const QDateTime dt = QDateTime::fromString(v.toString(), Qt::ISODate);
    return dt.isValid() ? qMax<qint64>(0, dt.toMSecsSinceEpoch() / 1000) : 0;
}

bool fail(QString *error, const QString &message)
{
    if (error)
        *error = message;
    return false;
}
} // namespace

QByteArray Backup::toJson(const QVector<BackupEntry> &entries, qint64 exportedAt, const QString &conference)
{
    QJsonArray sessions;
    for (const BackupEntry &e : entries) {
        QJsonObject o;
        o.insert(QStringLiteral("guid"), e.guid);
        if (!e.title.isEmpty())
            o.insert(QStringLiteral("title"), e.title);
        o.insert(QStringLiteral("marked_at"), isoOrNull(e.markedAt));
        if (e.progress.isValid() || e.progress.lastWatchedAt > 0) {
            o.insert(QStringLiteral("position_ms"), double(e.progress.positionMs));
            o.insert(QStringLiteral("duration_ms"), double(e.progress.durationMs));
            o.insert(QStringLiteral("watched_at"), isoOrNull(e.progress.watchedAt));
            o.insert(QStringLiteral("last_watched_at"), isoOrNull(e.progress.lastWatchedAt));
        }
        sessions.append(o);
    }
    QJsonObject root;
    root.insert(QStringLiteral("format"), QString::fromLatin1(FormatName));
    root.insert(QStringLiteral("version"), Version);
    root.insert(QStringLiteral("exported_at"), isoOrNull(exportedAt));
    if (!conference.isEmpty())
        root.insert(QStringLiteral("conference"), conference);
    root.insert(QStringLiteral("sessions"), sessions);
    return QJsonDocument(root).toJson(QJsonDocument::Indented);
}

bool Backup::parse(const QByteArray &json, QVector<BackupEntry> *entries, QString *error)
{
    QJsonParseError pe;
    const QJsonDocument doc = QJsonDocument::fromJson(json, &pe);
    if (pe.error != QJsonParseError::NoError || !doc.isObject())
        return fail(error, QStringLiteral("Keine gültige JSON-Datei"));
    const QJsonObject root = doc.object();
    if (root.value(QStringLiteral("format")).toString() != QLatin1String(FormatName))
        return fail(error, QStringLiteral("Keine Chaosfish-Sicherung"));
    const int version = root.value(QStringLiteral("version")).toInt();
    if (version < 1 || version > Version)
        return fail(error, QStringLiteral("Sicherung von einer neueren Chaosfish-Version (Format %1)").arg(version));
    const QJsonValue sessions = root.value(QStringLiteral("sessions"));
    if (!sessions.isArray())
        return fail(error, QStringLiteral("Sicherung ohne Sessions"));

    QVector<BackupEntry> out;
    for (const QJsonValue &v : sessions.toArray()) {
        const QJsonObject o = v.toObject();
        BackupEntry e;
        e.guid = o.value(QStringLiteral("guid")).toString();
        if (e.guid.isEmpty())
            continue;
        e.title = o.value(QStringLiteral("title")).toString();
        e.markedAt = secsFromIso(o.value(QStringLiteral("marked_at")));
        e.progress.positionMs = qMax<qint64>(0, qint64(o.value(QStringLiteral("position_ms")).toDouble()));
        e.progress.durationMs = qMax<qint64>(0, qint64(o.value(QStringLiteral("duration_ms")).toDouble()));
        e.progress.watchedAt = secsFromIso(o.value(QStringLiteral("watched_at")));
        e.progress.lastWatchedAt = secsFromIso(o.value(QStringLiteral("last_watched_at")));
        out.append(e);
    }
    *entries = out;
    return true;
}

ProgressEntry Backup::mergeProgress(const ProgressEntry &local, const ProgressEntry &incoming)
{
    if (!incoming.isValid())
        return local;
    if (!local.isValid())
        return incoming;
    const bool takeIncoming = incoming.lastWatchedAt > local.lastWatchedAt;
    ProgressEntry winner = takeIncoming ? incoming : local;
    const ProgressEntry &other = takeIncoming ? local : incoming;
    if (winner.watchedAt <= 0)
        winner.watchedAt = other.watchedAt;
    else if (other.watchedAt > 0)
        winner.watchedAt = qMin(winner.watchedAt, other.watchedAt);   // erstes Ansehen zählt
    if (winner.durationMs <= 0)
        winner.durationMs = other.durationMs;
    return winner;
}
