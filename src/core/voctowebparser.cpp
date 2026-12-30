// SPDX-License-Identifier: GPL-3.0-or-later
#include "voctowebparser.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>

bool VoctowebParser::parseConference(const QByteArray &json, QHash<QString, QString> *links, QString *error,
                                     QHash<QString, int> *viewCounts)
{
    QJsonParseError pe;
    const QJsonDocument doc = QJsonDocument::fromJson(json, &pe);
    if (pe.error != QJsonParseError::NoError) {
        if (error)
            *error = pe.errorString();
        return false;
    }
    const QJsonValue events = doc.object().value(QLatin1String("events"));
    if (!events.isArray()) {
        if (error)
            *error = QStringLiteral("not a voctoweb conference (events missing)");
        return false;
    }
    QHash<QString, QString> out;
    QHash<QString, int> views;
    for (const QJsonValue &ev : events.toArray()) {
        const QJsonObject e = ev.toObject();
        const QString guid = e.value(QLatin1String("guid")).toString();
        QString link = e.value(QLatin1String("frontend_link")).toString();
        if (link.isEmpty()) {
            const QString slug = e.value(QLatin1String("slug")).toString();
            if (!slug.isEmpty())
                link = QStringLiteral("https://media.ccc.de/v/") + slug;
        }
        if (!guid.isEmpty() && !link.isEmpty()) {
            out.insert(guid, link);
            views.insert(guid, e.value(QLatin1String("view_count")).toInt());
        }
    }
    *links = out;
    if (viewCounts)
        *viewCounts = views;
    return true;
}

bool VoctowebParser::parseEvent(const QByteArray &json, EventRecordings *out, QString *error)
{
    QJsonParseError pe;
    const QJsonDocument doc = QJsonDocument::fromJson(json, &pe);
    if (pe.error != QJsonParseError::NoError || !doc.isObject()) {
        if (error)
            *error = pe.error != QJsonParseError::NoError ? pe.errorString() : QStringLiteral("kein Objekt");
        return false;
    }
    const QJsonObject o = doc.object();
    EventRecordings e;
    e.guid = o.value(QStringLiteral("guid")).toString();
    e.originalLanguage = o.value(QStringLiteral("original_language")).toString();
    e.frontendLink = o.value(QStringLiteral("frontend_link")).toString();
    e.duration = o.value(QStringLiteral("duration")).toInt();
    for (const QJsonValue &v : o.value(QStringLiteral("recordings")).toArray()) {
        const QJsonObject r = v.toObject();
        Recording rec;
        rec.folder = r.value(QStringLiteral("folder")).toString();
        rec.mimeType = r.value(QStringLiteral("mime_type")).toString();
        rec.language = r.value(QStringLiteral("language")).toString();
        rec.url = r.value(QStringLiteral("recording_url")).toString();
        rec.width = r.value(QStringLiteral("width")).toInt();
        rec.height = r.value(QStringLiteral("height")).toInt();
        rec.sizeMb = r.value(QStringLiteral("size")).toInt();
        rec.highQuality = r.value(QStringLiteral("high_quality")).toBool();
        if (!rec.url.isEmpty())
            e.recordings.append(rec);
    }
    if (e.guid.isEmpty()) {
        if (error)
            *error = QStringLiteral("event without guid");
        return false;
    }
    *out = e;
    return true;
}

QString EventRecordings::videoUrl(const QString &language, bool *usedOriginal) const
{
    if (usedOriginal)
        *usedOriginal = false;
    const QString lang = language.isEmpty() ? originalLanguage : language;
    auto isMp4 = [](const Recording &r) { return r.mimeType == QLatin1String("video/mp4"); };
    auto isHd = [](const Recording &r) { return r.highQuality || r.height >= 720; };
    // Rang: kleiner ist besser
    auto rank = [&](const Recording &r) {
        if (!isMp4(r))
            return r.mimeType.startsWith(QLatin1String("video/")) ? 50 : 1000;
        const bool exact = !lang.isEmpty() && r.language == lang;
        const bool contains = !lang.isEmpty() && r.language.split(QLatin1Char('-')).contains(lang);
        if (isHd(r))
            return exact ? 0 : (contains ? 1 : 2);
        return exact ? 10 : (contains ? 11 : 12);
    };
    const Recording *best = nullptr;
    int bestRank = 1000;
    for (const Recording &r : recordings) {
        const int k = rank(r);
        if (k < bestRank) {
            best = &r;
            bestRank = k;
        }
    }
    // Gewünschte Sprache fehlt als eigene Datei: Originalsprache (ADR-012). Eine Mehrspur-Datei
    // zählt nicht, weil QtMultimedia die Tonspur nicht wählen kann.
    const bool matched = bestRank == 0 || bestRank == 10;
    if (!language.isEmpty() && language != originalLanguage && !matched) {
        if (usedOriginal)
            *usedOriginal = true;
        return videoUrl(QString());
    }
    return best ? best->url : QString();
}

Recording EventRecordings::downloadRecording(const QString &quality, const QString &language,
                                            bool *usedOriginal) const
{
    if (usedOriginal)
        *usedOriginal = false;
    const QString lang = language.isEmpty() ? originalLanguage : language;
    const bool wantsOther = !language.isEmpty() && language != originalLanguage;

    if (quality == QLatin1String("audio")) {
        // MP3 spielt GStreamer sicher; Opus nur, wenn es nichts anderes gibt.
        const Recording *best = nullptr;
        int bestRank = 1000;
        for (const Recording &r : recordings) {
            if (!r.isAudio())
                continue;
            const bool mp3 = r.mimeType == QLatin1String("audio/mpeg");
            int k = r.language == lang ? 0 : (r.language == originalLanguage ? 1 : 2);
            if (!mp3)
                k += 10;
            if (k < bestRank) {
                best = &r;
                bestRank = k;
            }
        }
        if (best) {
            if (usedOriginal)
                *usedOriginal = wantsOther && best->language != lang;
            return *best;
        }
        return downloadRecording(QStringLiteral("sd"), language, usedOriginal);
    }

    if (quality == QLatin1String("sd")) {
        // Eigene Datei in der Wunschsprache vor Mehrspur; Mehrspur spielt das Original (ADR-012).
        const Recording *best = nullptr;
        int bestRank = 1000;
        for (const Recording &r : recordings) {
            if (r.mimeType != QLatin1String("video/mp4") || r.highQuality || r.height >= 720)
                continue;
            const int k = r.language == lang ? 0 : (r.language.split(QLatin1Char('-')).contains(originalLanguage) ? 1 : 2);
            if (k < bestRank) {
                best = &r;
                bestRank = k;
            }
        }
        if (best) {
            if (usedOriginal)
                *usedOriginal = wantsOther && best->language != lang;
            return *best;
        }
    }

    const QString url = videoUrl(language, usedOriginal);
    for (const Recording &r : recordings)
        if (r.url == url && !url.isEmpty())
            return r;
    return Recording();
}
