// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "livestreams.h"
#include "schedule.h"

#include <QAbstractListModel>
#include <QSet>

// Räume mit Livestream, in der Reihenfolge von streaming.media.ccc.de (Hauptsäle zuerst).
class LivestreamModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    Q_PROPERTY(bool streaming READ streaming NOTIFY countChanged)
    Q_PROPERTY(QString conferenceTitle READ conferenceTitle NOTIFY countChanged)

public:
    enum Role {
        SlugRole = Qt::UserRole + 1,
        NameRole,
        GroupRole,
        RoomGuidRole,
        ThumbRole,
        PosterRole,
        LinkRole,
        CurrentGuidRole,
        CurrentTitleRole,
        CurrentSpeakerRole,
        CurrentTrackRole,
        CurrentTrackColorRole,
        CurrentStartRole,
        CurrentEndRole,
        CurrentStartUtcRole,
        CurrentEndUtcRole,
        CurrentSpecialRole,   // Pause, Tageswechsel …: keine Session
        CurrentMarkedRole,
        NextGuidRole,
        NextTitleRole,
        NextStartRole,
        NextSpecialRole,
        VideoUrlRole,
        AudioUrlRole,
        TranslatedVideoUrlRole,
        TranslatedAudioUrlRole,
    };

    explicit LivestreamModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool streaming() const { return m_conference.streaming; }
    QString conferenceTitle() const { return m_conference.title; }

    void setConference(const LiveConference &conference);
    // Für Track-Farben (gleiche Farben wie im Fahrplan).
    void setSchedule(const Schedule &schedule);
    void setMarkedGuids(const QSet<QString> &guids);
    void setMarked(const QString &guid, bool marked);

    // Zeile des Raums mit dieser Raum-guid oder diesem Slug; -1, wenn es keinen Stream gibt.
    Q_INVOKABLE int rowForRoom(const QString &guidOrSlug) const;
    // Werte einer Zeile für den Player (QML hat keinen direkten Zugriff auf Rollen per Zeile).
    Q_INVOKABLE QVariantMap get(int row) const;

signals:
    void countChanged();

private:
    QString trackColor(const QString &trackName) const;

    LiveConference m_conference;
    QHash<QString, QString> m_trackColors; // Name und Slug, jeweils klein geschrieben
    QSet<QString> m_marked;
};
