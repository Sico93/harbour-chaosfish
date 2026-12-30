// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduleparser.h"

#include <QRegularExpression>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>

namespace {

// Tage seit 1970-01-01 für ein Datum im gregorianischen Kalender (H. Hinnant).
qint64 daysFromCivil(int y, int m, int d)
{
    y -= m <= 2 ? 1 : 0;
    const int era = (y >= 0 ? y : y - 399) / 400;
    const int yoe = y - era * 400;
    const int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return qint64(era) * 146097 + doe - 719468;
}

bool readInt(const QString &s, int pos, int len, int *out)
{
    if (pos + len > s.size())
        return false;
    int v = 0;
    for (int i = pos; i < pos + len; ++i) {
        const QChar c = s.at(i);
        if (!c.isDigit())
            return false;
        v = v * 10 + c.digitValue();
    }
    *out = v;
    return true;
}

QString str(const QJsonObject &o, const char *key)
{
    return o.value(QLatin1String(key)).toString();
}

QStringList stringList(const QJsonValue &v)
{
    QStringList out;
    const QJsonArray a = v.toArray();
    for (const QJsonValue &x : a) {
        if (x.isString())
            out << x.toString();
    }
    return out;
}

} // namespace

qint64 ScheduleParser::parseIsoUtc(const QString &s)
{
    // 0123456789012345678
    // 2026-12-27T11:00:00+01:00
    int y, mo, d, h, mi, sec;
    if (s.size() < 19 || s.at(4) != '-' || s.at(7) != '-'
        || (s.at(10) != 'T' && s.at(10) != ' ') || s.at(13) != ':' || s.at(16) != ':')
        return -1;
    if (!readInt(s, 0, 4, &y) || !readInt(s, 5, 2, &mo) || !readInt(s, 8, 2, &d)
        || !readInt(s, 11, 2, &h) || !readInt(s, 14, 2, &mi) || !readInt(s, 17, 2, &sec))
        return -1;
    if (mo < 1 || mo > 12 || d < 1 || d > 31 || h > 23 || mi > 59 || sec > 60)
        return -1;

    int pos = 19;
    if (pos < s.size() && s.at(pos) == '.') {
        ++pos;
        while (pos < s.size() && s.at(pos).isDigit())
            ++pos;
    }

    int offsetSec = 0;
    if (pos >= s.size())
        return -1; // ohne Zeitzone nicht eindeutig
    const QChar z = s.at(pos);
    if (z == 'Z') {
        ++pos;
    } else if (z == '+' || z == '-') {
        int oh, om;
        if (!readInt(s, pos + 1, 2, &oh))
            return -1;
        int mpos = pos + 3;
        if (mpos < s.size() && s.at(mpos) == ':')
            ++mpos;
        if (!readInt(s, mpos, 2, &om))
            return -1;
        offsetSec = (oh * 3600 + om * 60) * (z == '-' ? -1 : 1);
        pos = mpos + 2;
    } else {
        return -1;
    }
    if (pos != s.size())
        return -1;

    return daysFromCivil(y, mo, d) * 86400 + h * 3600 + mi * 60 + sec - offsetSec;
}

namespace {
// Link auf die neu angelegte Session aus der Beschreibung, z. B.
// „…/hub/de/event/search-engine-creator-meetup-2nd-winter-edition/“. Die Beschreibung ist
// ein Text oder ein Objekt je Sprache.
QString movedTarget(const QJsonValue &description)
{
    QStringList texts;
    if (description.isString()) {
        texts << description.toString();
    } else if (description.isObject()) {
        const QJsonObject o = description.toObject();
        for (auto it = o.constBegin(); it != o.constEnd(); ++it)
            texts << it.value().toString();
    }
    static const QRegularExpression re(QStringLiteral("/event/([A-Za-z0-9_-]+)/?"));
    for (const QString &text : texts) {
        const QRegularExpressionMatch m = re.match(text);
        if (m.hasMatch())
            return m.captured(1);
    }
    return QString();
}
}

bool ScheduleParser::parseV2(const QByteArray &json, Schedule *out, QString *error)
{
    QJsonParseError pe;
    const QJsonDocument doc = QJsonDocument::fromJson(json, &pe);
    if (pe.error != QJsonParseError::NoError) {
        if (error)
            *error = pe.errorString();
        return false;
    }
    const QJsonObject schedule = doc.object().value(QLatin1String("schedule")).toObject();
    const QJsonObject conf = schedule.value(QLatin1String("conference")).toObject();
    const QJsonValue eventsValue = schedule.value(QLatin1String("events"));
    if (conf.isEmpty() || !eventsValue.isArray()) {
        if (error)
            *error = QStringLiteral("not a Schedule2 format (schedule.conference / schedule.events missing)");
        return false;
    }

    Schedule s;
    s.version = str(schedule, "version");
    s.acronym = str(conf, "acronym");
    s.title = str(conf, "title");
    const QJsonValue tz = conf.value(QLatin1String("timeZone"));
    s.timeZone = tz.isObject() ? str(tz.toObject(), "name") : tz.toString();

    const QJsonArray rooms = conf.value(QLatin1String("rooms")).toArray();
    s.rooms.reserve(rooms.size());
    for (const QJsonValue &rv : rooms) {
        const QJsonObject r = rv.toObject();
        Room room;
        room.guid = str(r, "guid");
        if (room.guid.isEmpty())
            continue;
        room.name = str(r, "name");
        room.slug = str(r, "slug");
        room.recording = str(r.value(QLatin1String("features")).toObject(), "recording");
        room.streamId = str(r.value(QLatin1String("stream")).toObject(), "id");
        const QJsonValue links = r.value(QLatin1String("links"));
        if (links.isArray())
            room.linksJson = QString::fromUtf8(QJsonDocument(links.toArray()).toJson(QJsonDocument::Compact));
        s.rooms.append(room);
    }

    const QJsonArray tracks = conf.value(QLatin1String("tracks")).toArray();
    for (const QJsonValue &tv : tracks) {
        const QJsonObject o = tv.toObject();
        Track track;
        track.slug = str(o, "slug");
        track.name = str(o, "name");
        const QJsonValue colors = o.value(QLatin1String("colors"));
        if (colors.isObject()) {
            const QJsonObject c = colors.toObject();
            // Sailfish ist meist dunkel; "light" als Ersatz.
            track.color = c.contains(QLatin1String("dark")) ? str(c, "dark") : str(c, "light");
        } else {
            track.color = str(o, "color");
        }
        if (!track.slug.isEmpty() || !track.name.isEmpty())
            s.tracks.append(track);
    }

    const QJsonArray days = conf.value(QLatin1String("days")).toArray();
    for (const QJsonValue &dv : days) {
        const QJsonObject o = dv.toObject();
        Day day;
        day.index = o.value(QLatin1String("index")).toInt();
        day.date = str(o, "date");
        day.startUtc = parseIsoUtc(str(o, "start"));
        day.endUtc = parseIsoUtc(str(o, "end"));
        if (day.index > 0 && day.startUtc >= 0 && day.endUtc > day.startUtc)
            s.days.append(day);
    }

    const QJsonArray events = eventsValue.toArray();
    s.sessions.reserve(events.size());
    for (const QJsonValue &ev : events) {
        const QJsonObject e = ev.toObject();
        Session t;
        t.guid = str(e, "guid");
        if (t.guid.isEmpty())
            continue;
        t.slug = str(e, "slug");
        t.title = str(e, "title");
        t.subtitle = str(e, "subtitle");
        t.type = str(e, "type");
        t.state = str(e, "state");
        t.url = str(e, "url");
        t.startUtc = parseIsoUtc(str(e, "start"));
        t.endUtc = parseIsoUtc(str(e, "end"));
        t.languages = stringList(e.value(QLatin1String("languages")));
        const QJsonValue description = e.value(QLatin1String("description"));
        if (t.title.contains(QLatin1String("(moved event)"), Qt::CaseInsensitive))
            t.movedToSlug = movedTarget(description);
        if (description.isString()) {
            t.descriptions.insert(QString(), description.toString());
        } else if (description.isObject()) {
            const QJsonObject o = description.toObject();
            for (auto it = o.constBegin(); it != o.constEnd(); ++it) {
                if (it.value().isString())
                    t.descriptions.insert(it.key(), it.value().toString());
            }
        }
        const QJsonValue abstract = e.value(QLatin1String("abstract"));
        if (abstract.isString()) {
            t.abstract = abstract.toString().trimmed();
        } else if (abstract.isObject()) {
            // wie die Beschreibung, falls die Quelle das einmal je Sprache liefert
            Session tmp;
            tmp.languages = t.languages;
            const QJsonObject o = abstract.toObject();
            for (auto it = o.constBegin(); it != o.constEnd(); ++it)
                tmp.descriptions.insert(it.key(), it.value().toString());
            t.abstract = tmp.descriptionFor(QString());
        }

        const QJsonValue track = e.value(QLatin1String("track"));
        if (track.isObject()) {
            const QJsonObject to = track.toObject();
            t.track = to.contains(QLatin1String("name")) ? str(to, "name") : str(to, "slug");
        } else {
            t.track = track.toString();
        }

        const QJsonValue room = e.value(QLatin1String("room"));
        if (room.isObject())
            t.roomGuid = str(room.toObject(), "guid");

        const QStringList flags = stringList(e.value(QLatin1String("flags")));
        t.doNotRecord = flags.contains(QLatin1String("DO_NOT_RECORD"));
        t.selfOrganized = flags.contains(QLatin1String("SELF_ORGANIZED"));

        const QJsonArray participants = e.value(QLatin1String("participants")).toArray();
        for (const QJsonValue &pv : participants) {
            const QString name = str(pv.toObject(), "name");
            if (!name.isEmpty())
                t.persons << name;
        }
        s.sessions.append(t);
    }

    *out = s;
    return true;
}
