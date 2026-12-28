// SPDX-License-Identifier: GPL-3.0-or-later
#include "schedulemodel.h"

#include <QDateTime>
#include <QLocale>
#include <algorithm>

ScheduleModel::ScheduleModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int ScheduleModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_visible.size();
}

QHash<int, QByteArray> ScheduleModel::roleNames() const
{
    QHash<int, QByteArray> r;
    r[GuidRole] = "guid";
    r[TitleRole] = "title";
    r[SubtitleRole] = "subtitle";
    r[TypeRole] = "type";
    r[TrackRole] = "track";
    r[RoomRole] = "room";
    r[PersonsRole] = "persons";
    r[LanguagesRole] = "languages";
    r[DayRole] = "day";
    r[StartTimeRole] = "startTime";
    r[EndTimeRole] = "endTime";
    r[StartUtcRole] = "startUtc";
    r[RecordingStatusRole] = "recordingStatus";
    r[StateRole] = "state";
    r[UrlRole] = "url";
    r[SelfOrganizedRole] = "selfOrganized";
    return r;
}

RecordingStatus::Status ScheduleModel::statusAt(int row) const
{
    return m_status.at(m_visible.at(row));
}

QVariant ScheduleModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_visible.size())
        return QVariant();
    const int ti = m_visible.at(index.row());
    const Session &t = m_schedule.sessions.at(ti);

    auto local = [this](qint64 utc) {
        return QDateTime::fromMSecsSinceEpoch(utc * 1000, m_zone);
    };

    switch (role) {
    case GuidRole: return t.guid;
    case TitleRole: return t.title;
    case SubtitleRole: return t.subtitle;
    case TypeRole: return t.type;
    case TrackRole: return t.track;
    case RoomRole: {
        const Room *r = m_schedule.roomByGuid(t.roomGuid);
        return r ? r->name : QString();
    }
    case PersonsRole: return t.persons.join(QStringLiteral(", "));
    case LanguagesRole: return t.languages.join(QStringLiteral(", "));
    case DayRole:
        return t.startUtc < 0 ? QString() : QLocale().toString(local(t.startUtc).date(), QStringLiteral("dddd, d.M."));
    case StartTimeRole:
        return t.startUtc < 0 ? QString() : local(t.startUtc).toString(QStringLiteral("HH:mm"));
    case EndTimeRole:
        return t.endUtc < 0 ? QString() : local(t.endUtc).toString(QStringLiteral("HH:mm"));
    case StartUtcRole: return t.startUtc;
    case RecordingStatusRole: return RecordingStatus::statusName(m_status.at(ti));
    case StateRole: return t.state;
    case UrlRole: return t.url;
    case SelfOrganizedRole: return t.selfOrganized;
    }
    return QVariant();
}

void ScheduleModel::setSchedule(const Schedule &schedule)
{
    beginResetModel();
    m_schedule = schedule;
    // DELETED wird ausgeblendet (ADR-008), CANCELED bleibt sichtbar.
    m_schedule.sessions.erase(std::remove_if(m_schedule.sessions.begin(), m_schedule.sessions.end(),
                                          [](const Session &t) { return t.state == QLatin1String("DELETED"); }),
                           m_schedule.sessions.end());
    m_zone = QTimeZone(m_schedule.timeZone.toUtf8());
    if (!m_zone.isValid())
        m_zone = QTimeZone::systemTimeZone();

    m_sorted.resize(m_schedule.sessions.size());
    for (int i = 0; i < m_sorted.size(); ++i)
        m_sorted[i] = i;
    const QVector<Session> &sessions = m_schedule.sessions;
    std::stable_sort(m_sorted.begin(), m_sorted.end(), [&sessions, this](int a, int b) {
        const Session &ta = sessions.at(a);
        const Session &tb = sessions.at(b);
        if (ta.startUtc != tb.startUtc)
            return ta.startUtc < tb.startUtc;
        const Room *ra = m_schedule.roomByGuid(ta.roomGuid);
        const Room *rb = m_schedule.roomByGuid(tb.roomGuid);
        return (ra ? ra->name : QString()) < (rb ? rb->name : QString());
    });
    rebuild();
    endResetModel();
    emit scheduleChanged();
    emit countChanged();
}

void ScheduleModel::setRecordedGuids(const QSet<QString> &guids)
{
    beginResetModel();
    m_recorded = guids;
    rebuild();
    endResetModel();
    emit countChanged();
}

QString ScheduleModel::mode() const
{
    return RecordingStatus::modeName(m_mode);
}

void ScheduleModel::setMode(const QString &mode)
{
    const RecordingStatus::Mode m = RecordingStatus::modeFromString(mode, m_mode);
    if (m == m_mode)
        return;
    beginResetModel();
    m_mode = m;
    rebuild();
    endResetModel();
    emit modeChanged();
    emit countChanged();
}

void ScheduleModel::rebuild()
{
    const QVector<Session> &sessions = m_schedule.sessions;
    m_status.resize(sessions.size());
    for (int i = 0; i < sessions.size(); ++i) {
        const Session &t = sessions.at(i);
        m_status[i] = RecordingStatus::compute(t, m_schedule.roomByGuid(t.roomGuid), m_recorded.contains(t.guid));
    }
    m_visible.clear();
    m_visible.reserve(m_sorted.size());
    for (int i : m_sorted) {
        if (RecordingStatus::visibleIn(m_mode, m_status.at(i)))
            m_visible.append(i);
    }
}
