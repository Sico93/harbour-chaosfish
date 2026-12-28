// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QByteArray>
#include <QString>
#include <QVector>

// Stand von streaming.media.ccc.de (streams/v2.json), siehe Entwurf 5.2.

struct LiveTalk {
    QString guid;
    QString title;
    QString speaker;
    QString track;
    QString url;
    QString special;     // "gap", "pause", "daychange" …; leer bei einer echten Session
    QString startText;   // "11:00" in Ortszeit der Veranstaltung (tstart)
    QString endText;
    qint64 startUtc = -1;
    qint64 endUtc = -1;

    bool isValid() const { return startUtc >= 0 || !title.isEmpty(); }
    bool isSession() const { return special.isEmpty() && !guid.isEmpty(); }
};

struct LiveStream {
    QString slug;        // hd-native, audio-native, hd-translated …
    QString display;
    QString type;        // video, audio, hls (Sammel-Eintrag ohne eigene URL)
    bool translated = false;
    QString hlsUrl;
    int width = 0;
    int height = 0;
};

struct LiveRoom {
    QString group;       // "Main Halls", "Other"
    QString guid;        // Raum-guid wie im Fahrplan
    QString slug;
    QString name;
    QString thumb;
    QString poster;
    QString link;        // Seite auf streaming.media.ccc.de
    LiveTalk current;
    LiveTalk next;
    QVector<LiveStream> streams;

    // Größtes Video in Originalsprache bzw. übersetzt; leer, wenn es keins gibt.
    QString videoUrl(bool translated = false) const;
    QString audioUrl(bool translated = false) const;
    bool hasTranslation() const;
};

struct LiveConference {
    QString slug;
    QString title;
    bool streaming = false;
    QVector<LiveRoom> rooms;
};

namespace LivestreamParser {
// Liest die Veranstaltung mit dem Slug aus streams/v2.json. Fehlt sie, ist das kein Fehler:
// außerhalb der Veranstaltung ist die Liste leer (*found = false).
bool parse(const QByteArray &json, const QString &conferenceSlug, LiveConference *out, bool *found,
           QString *error);
}
