// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QByteArray>
#include <QHash>
#include <QString>
#include <QVector>

struct Recording {
    QString folder;     // h264-hd, h264-sd, webm-hd, mp3 …
    QString mimeType;   // video/mp4, audio/mpeg …
    QString language;   // ISO 639-2, mehrere mit "-": "deu-eng-spa"
    QString url;
    int width = 0;
    int height = 0;
    int sizeMb = 0;     // Größe laut API in MB, 0 = unbekannt
    bool highQuality = false;

    bool isAudio() const { return mimeType.startsWith(QLatin1String("audio/")); }
};

// GET https://api.media.ccc.de/public/events/<guid>
struct EventRecordings {
    QString guid;
    QString originalLanguage;
    QString frontendLink;
    int duration = 0;   // Sekunden
    QVector<Recording> recordings;

    // Datei für den Player (ADR-012, „immer HD“): H.264/MP4 in HD als eigene Datei in der
    // Wunschsprache, sonst HD-Mehrspur, sonst SD, sonst irgendein MP4. Leer = kein Video.
    // language leer = Originalsprache.
    // usedOriginal: gesetzt, wenn die Wunschsprache nicht als eigene Datei vorliegt und das Original läuft.
    QString videoUrl(const QString &language = QString(), bool *usedOriginal = nullptr) const;

    // Datei für einen Download (ADR-013). quality: "hd" wie videoUrl(), "sd" = H.264 in SD
    // (meist Mehrspur, dann läuft das Original), "audio" = MP3 in der Wunschsprache, sonst
    // im Original. Fehlt die Stufe, die nächstbessere. url leer = nichts Passendes.
    Recording downloadRecording(const QString &quality, const QString &language = QString(),
                                bool *usedOriginal = nullptr) const;
};

// Liest GET https://api.media.ccc.de/public/conferences/<acronym> (ADR-009).
// Ergebnis: guid -> Link auf die Seite der Aufzeichnung (frontend_link),
// optional guid -> Klickzahl (view_count) für die Seite „Aufzeichnungen“.
class VoctowebParser
{
public:
    static bool parseConference(const QByteArray &json, QHash<QString, QString> *links, QString *error,
                                QHash<QString, int> *viewCounts = nullptr);
    static bool parseEvent(const QByteArray &json, EventRecordings *out, QString *error);
};
