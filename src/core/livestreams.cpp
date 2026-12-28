// SPDX-License-Identifier: GPL-3.0-or-later
#include "livestreams.h"

#include "scheduleparser.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace {

QString pickUrl(const QVector<LiveStream> &streams, const QString &type, bool translated)
{
    const LiveStream *best = nullptr;
    for (const LiveStream &s : streams) {
        if (s.type != type || s.translated != translated || s.hlsUrl.isEmpty())
            continue;
        if (!best || s.width * s.height > best->width * best->height)
            best = &s;
    }
    return best ? best->hlsUrl : QString();
}

LiveTalk readTalk(const QJsonValue &v)
{
    LiveTalk t;
    const QJsonObject o = v.toObject();
    if (o.isEmpty())
        return t;
    t.guid = o.value(QStringLiteral("guid")).toString();
    t.title = o.value(QStringLiteral("title")).toString();
    t.speaker = o.value(QStringLiteral("speaker")).toString();
    t.track = o.value(QStringLiteral("track")).toString();
    t.url = o.value(QStringLiteral("url")).toString();
    t.special = o.value(QStringLiteral("special")).toString();
    t.startText = o.value(QStringLiteral("tstart")).toString();
    t.endText = o.value(QStringLiteral("tend")).toString();
    // fstart/fend sind ISO mit Zone; start/end sind Unix-Sekunden. Beides vorhanden, ISO bevorzugt.
    t.startUtc = ScheduleParser::parseIsoUtc(o.value(QStringLiteral("fstart")).toString());
    t.endUtc = ScheduleParser::parseIsoUtc(o.value(QStringLiteral("fend")).toString());
    if (t.startUtc < 0 && o.value(QStringLiteral("start")).isDouble())
        t.startUtc = qint64(o.value(QStringLiteral("start")).toDouble());
    if (t.endUtc < 0 && o.value(QStringLiteral("end")).isDouble())
        t.endUtc = qint64(o.value(QStringLiteral("end")).toDouble());
    return t;
}

} // namespace

QString LiveRoom::videoUrl(bool translated) const { return pickUrl(streams, QStringLiteral("video"), translated); }
QString LiveRoom::audioUrl(bool translated) const { return pickUrl(streams, QStringLiteral("audio"), translated); }

bool LiveRoom::hasTranslation() const
{
    for (const LiveStream &s : streams) {
        if (s.translated && !s.hlsUrl.isEmpty())
            return true;
    }
    return false;
}

bool LivestreamParser::parse(const QByteArray &json, const QString &conferenceSlug, LiveConference *out,
                             bool *found, QString *error)
{
    *found = false;
    QJsonParseError pe;
    const QJsonDocument doc = QJsonDocument::fromJson(json, &pe);
    if (pe.error != QJsonParseError::NoError || !doc.isArray()) {
        if (error)
            *error = pe.error != QJsonParseError::NoError ? pe.errorString() : QStringLiteral("keine Liste");
        return false;
    }
    for (const QJsonValue &cv : doc.array()) {
        const QJsonObject c = cv.toObject();
        if (c.value(QStringLiteral("slug")).toString() != conferenceSlug)
            continue;
        LiveConference conf;
        conf.slug = conferenceSlug;
        conf.title = c.value(QStringLiteral("conference")).toString();
        conf.streaming = c.value(QStringLiteral("isCurrentlyStreaming")).toBool();
        for (const QJsonValue &gv : c.value(QStringLiteral("groups")).toArray()) {
            const QJsonObject g = gv.toObject();
            const QString group = g.value(QStringLiteral("group")).toString();
            for (const QJsonValue &rv : g.value(QStringLiteral("rooms")).toArray()) {
                const QJsonObject r = rv.toObject();
                LiveRoom room;
                room.group = group;
                room.guid = r.value(QStringLiteral("guid")).toString();
                room.slug = r.value(QStringLiteral("slug")).toString();
                room.name = r.value(QStringLiteral("display")).toString().trimmed();
                if (room.name.isEmpty())
                    room.name = room.slug;
                room.thumb = r.value(QStringLiteral("thumb")).toString();
                room.poster = r.value(QStringLiteral("poster")).toString();
                room.link = r.value(QStringLiteral("link")).toString();
                const QJsonObject talks = r.value(QStringLiteral("talks")).toObject();
                room.current = readTalk(talks.value(QStringLiteral("current")));
                room.next = readTalk(talks.value(QStringLiteral("next")));
                for (const QJsonValue &sv : r.value(QStringLiteral("streams")).toArray()) {
                    const QJsonObject so = sv.toObject();
                    LiveStream s;
                    s.slug = so.value(QStringLiteral("slug")).toString();
                    s.display = so.value(QStringLiteral("display")).toString().trimmed();
                    s.type = so.value(QStringLiteral("type")).toString();
                    s.translated = so.value(QStringLiteral("isTranslated")).toBool();
                    s.hlsUrl = so.value(QStringLiteral("urls")).toObject()
                                   .value(QStringLiteral("hls")).toObject()
                                   .value(QStringLiteral("url")).toString();
                    const QJsonArray size = so.value(QStringLiteral("videoSize")).toArray();
                    if (size.size() == 2) {
                        s.width = size.at(0).toInt();
                        s.height = size.at(1).toInt();
                    }
                    room.streams.append(s);
                }
                if (!room.slug.isEmpty())
                    conf.rooms.append(room);
            }
        }
        *out = conf;
        *found = true;
        return true;
    }
    return true;
}
