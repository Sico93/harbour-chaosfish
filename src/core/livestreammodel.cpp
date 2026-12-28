// SPDX-License-Identifier: GPL-3.0-or-later
#include "livestreammodel.h"

LivestreamModel::LivestreamModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int LivestreamModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_conference.rooms.size();
}

QHash<int, QByteArray> LivestreamModel::roleNames() const
{
    QHash<int, QByteArray> r;
    r[SlugRole] = "slug";
    r[NameRole] = "name";
    r[GroupRole] = "group";
    r[RoomGuidRole] = "roomGuid";
    r[ThumbRole] = "thumb";
    r[PosterRole] = "poster";
    r[LinkRole] = "link";
    r[CurrentGuidRole] = "currentGuid";
    r[CurrentTitleRole] = "currentTitle";
    r[CurrentSpeakerRole] = "currentSpeaker";
    r[CurrentTrackRole] = "currentTrack";
    r[CurrentTrackColorRole] = "currentTrackColor";
    r[CurrentStartRole] = "currentStart";
    r[CurrentEndRole] = "currentEnd";
    r[CurrentStartUtcRole] = "currentStartUtc";
    r[CurrentEndUtcRole] = "currentEndUtc";
    r[CurrentSpecialRole] = "currentSpecial";
    r[CurrentMarkedRole] = "currentMarked";
    r[NextGuidRole] = "nextGuid";
    r[NextTitleRole] = "nextTitle";
    r[NextStartRole] = "nextStart";
    r[NextSpecialRole] = "nextSpecial";
    r[VideoUrlRole] = "videoUrl";
    r[AudioUrlRole] = "audioUrl";
    r[TranslatedVideoUrlRole] = "translatedVideoUrl";
    r[TranslatedAudioUrlRole] = "translatedAudioUrl";
    return r;
}

QVariant LivestreamModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_conference.rooms.size())
        return QVariant();
    const LiveRoom &r = m_conference.rooms.at(index.row());
    switch (role) {
    case SlugRole: return r.slug;
    case NameRole: return r.name;
    case GroupRole: return r.group;
    case RoomGuidRole: return r.guid;
    case ThumbRole: return r.thumb;
    case PosterRole: return r.poster;
    case LinkRole: return r.link;
    case CurrentGuidRole: return r.current.isSession() ? r.current.guid : QString();
    case CurrentTitleRole: return r.current.title;
    case CurrentSpeakerRole: return r.current.speaker;
    case CurrentTrackRole: return r.current.track;
    case CurrentTrackColorRole: return trackColor(r.current.track);
    case CurrentStartRole: return r.current.startText;
    case CurrentEndRole: return r.current.endText;
    case CurrentStartUtcRole: return double(r.current.startUtc);
    case CurrentEndUtcRole: return double(r.current.endUtc);
    case CurrentSpecialRole: return r.current.special;
    case CurrentMarkedRole: return r.current.isSession() && m_marked.contains(r.current.guid);
    case NextGuidRole: return r.next.isSession() ? r.next.guid : QString();
    case NextTitleRole: return r.next.title;
    case NextStartRole: return r.next.startText;
    case NextSpecialRole: return r.next.special;
    case VideoUrlRole: return r.videoUrl(false);
    case AudioUrlRole: return r.audioUrl(false);
    case TranslatedVideoUrlRole: return r.videoUrl(true);
    case TranslatedAudioUrlRole: return r.audioUrl(true);
    }
    return QVariant();
}

void LivestreamModel::setConference(const LiveConference &conference)
{
    // Gleiche Räume in gleicher Reihenfolge: nur Inhalte aktualisieren, damit die Liste nicht springt.
    bool sameRooms = conference.rooms.size() == m_conference.rooms.size();
    for (int i = 0; sameRooms && i < conference.rooms.size(); ++i)
        sameRooms = conference.rooms.at(i).slug == m_conference.rooms.at(i).slug;
    const bool countInfoChanged = conference.streaming != m_conference.streaming
                                  || conference.title != m_conference.title;
    if (sameRooms) {
        m_conference = conference;
        if (!m_conference.rooms.isEmpty())
            emit dataChanged(index(0), index(m_conference.rooms.size() - 1));
        if (countInfoChanged)
            emit countChanged();
        return;
    }
    beginResetModel();
    m_conference = conference;
    endResetModel();
    emit countChanged();
}

void LivestreamModel::setSchedule(const Schedule &schedule)
{
    m_trackColors.clear();
    for (const Track &t : schedule.tracks) {
        if (t.color.isEmpty())
            continue;
        m_trackColors.insert(t.name.toLower(), t.color);
        m_trackColors.insert(t.slug.toLower(), t.color);
    }
    if (!m_conference.rooms.isEmpty())
        emit dataChanged(index(0), index(m_conference.rooms.size() - 1), QVector<int>() << CurrentTrackColorRole);
}

void LivestreamModel::setMarkedGuids(const QSet<QString> &guids)
{
    m_marked = guids;
    if (!m_conference.rooms.isEmpty())
        emit dataChanged(index(0), index(m_conference.rooms.size() - 1), QVector<int>() << CurrentMarkedRole);
}

void LivestreamModel::setMarked(const QString &guid, bool marked)
{
    if (marked)
        m_marked.insert(guid);
    else
        m_marked.remove(guid);
    for (int i = 0; i < m_conference.rooms.size(); ++i) {
        if (m_conference.rooms.at(i).current.guid == guid)
            emit dataChanged(index(i), index(i), QVector<int>() << CurrentMarkedRole);
    }
}

int LivestreamModel::rowForRoom(const QString &guidOrSlug) const
{
    if (guidOrSlug.isEmpty())
        return -1;
    for (int i = 0; i < m_conference.rooms.size(); ++i) {
        const LiveRoom &r = m_conference.rooms.at(i);
        if (r.guid == guidOrSlug || r.slug == guidOrSlug)
            return i;
    }
    return -1;
}

QVariantMap LivestreamModel::get(int row) const
{
    QVariantMap m;
    if (row < 0 || row >= rowCount())
        return m;
    const QHash<int, QByteArray> names = roleNames();
    for (auto it = names.constBegin(); it != names.constEnd(); ++it)
        m.insert(QString::fromLatin1(it.value()), data(index(row), it.key()));
    return m;
}

QString LivestreamModel::trackColor(const QString &trackName) const
{
    return m_trackColors.value(trackName.toLower());
}
