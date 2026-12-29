// SPDX-License-Identifier: GPL-3.0-or-later
#include "schedulemodel.h"
#include "richtext.h"

#include <QCoreApplication>

#include <QDateTime>
#include <QLocale>
#include <QVariantMap>
#include <algorithm>

namespace {

// Ersatzfarben für Tracks ohne Farbangabe, stabil pro Name.
QString fallbackColor(const QString &key)
{
    static const char *palette[] = { "#e6194b", "#3cb44b", "#ffe119", "#4363d8", "#f58231",
                                     "#911eb4", "#46f0f0", "#f032e6", "#bcf60c", "#fabebe" };
    uint h = 0;
    for (const QChar c : key)
        h = h * 31 + c.unicode();
    return QString::fromLatin1(palette[h % (sizeof(palette) / sizeof(palette[0]))]);
}

} // namespace

ScheduleModel::ScheduleModel(bool onlyMarked, QObject *parent)
    : QAbstractListModel(parent)
    , m_onlyMarked(onlyMarked)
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
    r[TrackColorRole] = "trackColor";
    r[RoomRole] = "room";
    r[PersonsRole] = "persons";
    r[LanguagesRole] = "languages";
    r[DayRole] = "day";
    r[DayIndexRole] = "dayIndex";
    r[StartTimeRole] = "startTime";
    r[EndTimeRole] = "endTime";
    r[StartUtcRole] = "startUtc";
    r[EndUtcRole] = "endUtc";
    r[RecordingStatusRole] = "recordingStatus";
    r[MediaUrlRole] = "mediaUrl";
    r[StateRole] = "state";
    r[UrlRole] = "url";
    r[SelfOrganizedRole] = "selfOrganized";
    r[MarkedRole] = "marked";
    r[RoomGuidRole] = "roomGuid";
    r[ProgressRole] = "progress";
    r[WatchedRole] = "watched";
    r[RemainingMinutesRole] = "remainingMinutes";
    r[ResumeMsRole] = "resumeMs";
    r[WatchSectionRole] = "watchSection";
    r[WeekdayRole] = "weekday";
    r[MovedToGuidRole] = "movedToGuid";
    r[ViewCountRole] = "viewCount";
    return r;
}

RecordingStatus::Status ScheduleModel::statusAt(int row) const
{
    return m_status.at(m_visible.at(row));
}

QString ScheduleModel::dayLabel(int si) const
{
    const Session &s = m_schedule.sessions.at(si);
    if (s.startUtc < 0)
        return QString();
    const QDate date = QDateTime::fromMSecsSinceEpoch(s.startUtc * 1000, m_zone).date();
    const int day = m_sessionDay.at(si);
    if (day > 0) {
        // Congress-Tag statt Kalendertag: Sessions nach Mitternacht gehören zum Vortag.
        for (const Day &d : m_schedule.days) {
            if (d.index == day) {
                const QDate dayDate = QDate::fromString(d.date, Qt::ISODate);
                return tr("Tag %1 · %2").arg(day).arg(QLocale().toString(dayDate.isValid() ? dayDate : date,
                                                                         QStringLiteral("dddd, d.M.")));
            }
        }
    }
    return QLocale().toString(date, QStringLiteral("dddd, d.M."));
}

QVariant ScheduleModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_visible.size())
        return QVariant();
    return valueFor(m_visible.at(index.row()), role);
}

QVariant ScheduleModel::valueFor(int si, int role) const
{
    const Session &s = m_schedule.sessions.at(si);

    auto local = [this](qint64 utc) {
        return QDateTime::fromMSecsSinceEpoch(utc * 1000, m_zone);
    };

    switch (role) {
    case GuidRole: return s.guid;
    case TitleRole: return s.title;
    case SubtitleRole: return s.subtitle;
    case TypeRole: return s.type;
    case TrackRole: return m_trackName.at(si);
    case TrackColorRole: return m_trackColor.at(si);
    case RoomRole: return m_roomName.at(si);
    case PersonsRole: return s.persons.join(QStringLiteral(", "));
    case LanguagesRole: return s.languages.join(QStringLiteral(", "));
    case DayRole: return dayLabel(si);
    case DayIndexRole: return m_sessionDay.at(si);
    case StartTimeRole:
        return s.startUtc < 0 ? QString() : local(s.startUtc).toString(QStringLiteral("HH:mm"));
    case EndTimeRole:
        return s.endUtc < 0 ? QString() : local(s.endUtc).toString(QStringLiteral("HH:mm"));
    case StartUtcRole: return s.startUtc;
    case EndUtcRole: return s.endUtc;
    case RecordingStatusRole: return RecordingStatus::statusName(m_status.at(si));
    case MediaUrlRole: return m_recordings.value(s.guid);
    case StateRole: return s.state;
    case UrlRole: return s.url;
    case SelfOrganizedRole: return s.selfOrganized;
    case MarkedRole: return m_marked.contains(s.guid);
    case RoomGuidRole: return s.roomGuid;
    case ProgressRole: return Progress::fraction(m_progress.value(s.guid), m_threshold);
    case WatchedRole: return Progress::state(m_progress.value(s.guid), m_threshold) == Progress::Watched;
    case RemainingMinutesRole: return Progress::remainingMinutes(m_progress.value(s.guid), m_threshold);
    case ResumeMsRole: return double(Progress::resumePosition(m_progress.value(s.guid), m_threshold));
    case WatchSectionRole: return watchSectionName(watchSection(si));
    case MovedToGuidRole: {
        const Session *target = m_schedule.sessionBySlug(s.movedToSlug);
        return target ? target->guid : QString();
    }
    case ViewCountRole: return m_viewCounts.value(s.guid);
    case WeekdayRole: return s.startUtc < 0 ? QString() : QLocale().toString(local(s.startUtc), QStringLiteral("ddd"));
    }
    return QVariant();
}

void ScheduleModel::setSchedule(const Schedule &schedule)
{
    beginResetModel();
    m_schedule = schedule;
    // DELETED wird ausgeblendet (ADR-008), CANCELED bleibt sichtbar.
    m_schedule.sessions.erase(std::remove_if(m_schedule.sessions.begin(), m_schedule.sessions.end(),
                                             [](const Session &s) { return s.state == QLatin1String("DELETED"); }),
                              m_schedule.sessions.end());
    if (m_onlyMarked) {
        QSet<QString> present;
        for (const Session &s : m_schedule.sessions)
            present.insert(s.guid);
        for (const Session &g : m_ghosts)
            if (!present.contains(g.guid))
                m_schedule.sessions.append(g);
    }
    m_zone = QTimeZone(m_schedule.timeZone.toUtf8());
    if (!m_zone.isValid())
        m_zone = QTimeZone::systemTimeZone();
    bool dayExists = false;
    for (const Day &d : m_schedule.days)
        dayExists = dayExists || d.index == m_dayIndex;
    const bool dayReset = m_dayIndex != 0 && !dayExists;
    if (dayReset)
        m_dayIndex = 0;
    prepare();
    computeStatus();
    filter();
    endResetModel();
    emit scheduleChanged();
    emit tracksChanged();
    emit countChanged();
    if (dayReset)
        emit dayIndexChanged();
}

void ScheduleModel::prepare()
{
    const QVector<Session> &sessions = m_schedule.sessions;
    const int n = sessions.size();
    m_roomName.resize(n);
    m_trackName.resize(n);
    m_trackColor.resize(n);
    m_sessionDay.resize(n);
    m_searchBlob.resize(n);
    for (int i = 0; i < n; ++i) {
        const Session &s = sessions.at(i);
        const Room *room = m_schedule.roomByGuid(s.roomGuid);
        m_roomName[i] = room ? room->name : QString();
        const Track *track = m_schedule.trackBySlug(s.track);
        m_trackName[i] = track && !track->name.isEmpty() ? track->name : s.track;
        if (s.track.isEmpty())
            m_trackColor[i] = QString();
        else if (track && !track->color.isEmpty())
            m_trackColor[i] = track->color;
        else
            m_trackColor[i] = fallbackColor(m_trackName.at(i));
        m_sessionDay[i] = m_schedule.dayIndexFor(s.startUtc);
        m_searchBlob[i] = (s.title + QLatin1Char('\n') + s.subtitle + QLatin1Char('\n')
                           + s.persons.join(QStringLiteral(", ")) + QLatin1Char('\n') + m_roomName.at(i)
                           + QLatin1Char('\n') + m_trackName.at(i)).toLower();
    }

    m_sorted.resize(n);
    for (int i = 0; i < n; ++i)
        m_sorted[i] = i;
    std::stable_sort(m_sorted.begin(), m_sorted.end(), [&sessions, this](int a, int b) {
        const Session &sa = sessions.at(a);
        const Session &sb = sessions.at(b);
        if (sa.startUtc != sb.startUtc)
            return sa.startUtc < sb.startUtc;
        return m_roomName.at(a) < m_roomName.at(b);
    });
}

void ScheduleModel::computeStatus()
{
    const QVector<Session> &sessions = m_schedule.sessions;
    m_status.resize(sessions.size());
    for (int i = 0; i < sessions.size(); ++i) {
        const Session &s = sessions.at(i);
        m_status[i] = RecordingStatus::compute(s, m_schedule.roomByGuid(s.roomGuid), m_recordings.contains(s.guid));
    }
}

void ScheduleModel::filter()
{
    const QString needle = m_searchText.trimmed().toLower();
    m_visible.clear();
    m_visible.reserve(m_sorted.size());
    for (int i : m_sorted) {
        if (m_onlyMarked) {
            if (!m_marked.contains(m_schedule.sessions.at(i).guid))
                continue;
        } else {
            if (!passesFilters(i))
                continue;
            if (m_dayIndex > 0 && m_sessionDay.at(i) != m_dayIndex)
                continue;
        }
        if (!needle.isEmpty() && !m_searchBlob.at(i).contains(needle))
            continue;
        m_visible.append(i);
    }
    if (m_onlyMarked) {
        // Watchlist: nach Bereich, innerhalb nach Beginn (die Reihenfolge von m_sorted bleibt)
        QVector<int> rank(m_schedule.sessions.size());
        for (int i : m_visible)
            rank[i] = watchSection(i);
        std::stable_sort(m_visible.begin(), m_visible.end(), [&rank](int a, int b) { return rank.at(a) < rank.at(b); });
    }
    updateSummary();
}

void ScheduleModel::refilter()
{
    beginResetModel();
    filter();
    endResetModel();
    emit countChanged();
}

void ScheduleModel::setRecordings(const QHash<QString, QString> &links)
{
    const QVector<int> before = m_visible;
    m_recordings = links;
    computeStatus();
    filter();
    if (m_visible == before) {
        // Gleiche Zeilen: nur Status und Link aktualisieren, die Liste bleibt stehen.
        if (!m_visible.isEmpty())
            emit dataChanged(index(0), index(m_visible.size() - 1),
                             QVector<int>() << RecordingStatusRole << MediaUrlRole);
        return;
    }
    beginResetModel();
    endResetModel();
    emit countChanged();
}

void ScheduleModel::setViewCounts(const QHash<QString, int> &viewCounts)
{
    if (viewCounts == m_viewCounts)
        return;
    m_viewCounts = viewCounts;
    if (!m_visible.isEmpty())
        emit dataChanged(index(0), index(m_visible.size() - 1), QVector<int>() << ViewCountRole);
}

void ScheduleModel::setMarkedGuids(const QSet<QString> &guids)
{
    m_marked = guids;
    refilter();
}

void ScheduleModel::setMarked(const QString &guid, bool marked)
{
    if (marked == m_marked.contains(guid))
        return;
    if (marked)
        m_marked.insert(guid);
    else
        m_marked.remove(guid);
    if (m_onlyMarked) {
        refilter();
        return;
    }
    // Nur die betroffene Zeile aktualisieren, damit die Liste nicht springt.
    for (int row = 0; row < m_visible.size(); ++row) {
        if (m_schedule.sessions.at(m_visible.at(row)).guid == guid) {
            const QModelIndex idx = index(row);
            emit dataChanged(idx, idx, QVector<int>() << MarkedRole);
            break;
        }
    }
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
    m_mode = m;
    refilter();
    emit modeChanged();
}

void ScheduleModel::setHideUnknown(bool hide)
{
    if (hide == m_hideUnknown)
        return;
    m_hideUnknown = hide;
    refilter();
    emit hideUnknownChanged();
}

void ScheduleModel::setDayIndex(int index)
{
    if (index == m_dayIndex)
        return;
    m_dayIndex = index;
    refilter();
    emit dayIndexChanged();
}

void ScheduleModel::setSearchText(const QString &text)
{
    if (text == m_searchText)
        return;
    m_searchText = text;
    refilter();
    emit searchTextChanged();
}

QVariantList ScheduleModel::days() const
{
    QVariantList out;
    for (const Day &d : m_schedule.days) {
        const QDate date = QDate::fromString(d.date, Qt::ISODate);
        QVariantMap m;
        m.insert(QStringLiteral("index"), d.index);
        m.insert(QStringLiteral("label"),
                 tr("Tag %1 · %2").arg(d.index).arg(QLocale().toString(date, QStringLiteral("ddd d.M."))));
        out << m;
    }
    return out;
}

int ScheduleModel::rowForTime(qint64 utc) const
{
    if (m_visible.isEmpty())
        return -1;
    // Erste Session, die noch läuft und vor höchstens zwei Stunden begann, sonst die nächste.
    // Ganztägige Workshops (40c3: Lötworkshop 10–22 Uhr) würden den Sprung sonst an den
    // Morgen heften.
    const qint64 earliestStart = utc - NowLookbackSeconds;
    for (int row = 0; row < m_visible.size(); ++row) {
        const Session &s = m_schedule.sessions.at(m_visible.at(row));
        const qint64 end = s.endUtc >= 0 ? s.endUtc : s.startUtc;
        if (end > utc && s.startUtc >= earliestStart)
            return row;
    }
    // Nichts Passendes mehr: die erste noch laufende (lange) Session, sonst die letzte Zeile
    for (int row = 0; row < m_visible.size(); ++row) {
        const Session &s = m_schedule.sessions.at(m_visible.at(row));
        if ((s.endUtc >= 0 ? s.endUtc : s.startUtc) > utc)
            return row;
    }
    return m_visible.size() - 1;
}

QString ScheduleModel::nowGuid(qint64 utc) const
{
    if (m_onlyMarked)
        return QString();
    const int day = m_schedule.dayIndexFor(utc);
    const int row = rowForTime(utc);
    if (day <= 0 || row < 0)
        return QString();
    const int i = m_visible.at(row);
    const Session &s = m_schedule.sessions.at(i);
    if ((s.endUtc >= 0 ? s.endUtc : s.startUtc) <= utc || m_sessionDay.at(i) != day)
        return QString();
    return s.guid;
}

int ScheduleModel::rowForGuid(const QString &guid) const
{
    for (int row = 0; row < m_visible.size(); ++row) {
        if (m_schedule.sessions.at(m_visible.at(row)).guid == guid)
            return row;
    }
    return -1;
}

QString ScheduleModel::guidAt(int row) const
{
    if (row < 0 || row >= m_visible.size())
        return QString();
    return m_schedule.sessions.at(m_visible.at(row)).guid;
}

const Session *ScheduleModel::sessionByGuid(const QString &guid) const
{
    for (const Session &s : m_schedule.sessions) {
        if (s.guid == guid)
            return &s;
    }
    return nullptr;
}

QStringList ScheduleModel::hiddenTracks() const
{
    // Schleifen statt toList()/toSet(): in Qt 5.15 veraltet, ihr Ersatz fehlt in Qt 5.6.
    QStringList keys;
    for (const QString &k : m_hiddenTracks)
        keys << k;
    keys.sort();
    return keys;
}

void ScheduleModel::setHiddenTracks(const QStringList &keys)
{
    QSet<QString> hidden;
    for (const QString &k : keys)
        hidden.insert(k);
    if (hidden == m_hiddenTracks)
        return;
    m_hiddenTracks = hidden;
    if (!m_onlyMarked)
        refilter();
    emit hiddenTracksChanged();
    emit tracksChanged();
}

void ScheduleModel::setTrackHidden(const QString &key, bool hidden)
{
    QSet<QString> next = m_hiddenTracks;
    if (hidden)
        next.insert(key);
    else
        next.remove(key);
    QStringList keys;
    for (const QString &k : next)
        keys << k;
    setHiddenTracks(keys);
}

void ScheduleModel::showAllTracks()
{
    setHiddenTracks(QStringList());
}

QVariantList ScheduleModel::tracks() const
{
    QHash<QString, int> counts;
    QHash<QString, QString> colors;
    for (int i = 0; i < m_trackName.size(); ++i) {
        ++counts[m_trackName.at(i)];
        colors.insert(m_trackName.at(i), m_trackColor.at(i));
    }
    QStringList names = counts.keys();
    names.removeAll(QString());
    std::sort(names.begin(), names.end(), [](const QString &a, const QString &b) {
        return QString::localeAwareCompare(a, b) < 0;
    });
    if (counts.contains(QString()))
        names.append(QString());
    // Ausgeblendete Tracks, die es im Fahrplan nicht mehr gibt, bleiben ausgeblendet,
    // tauchen hier aber nicht auf.
    QVariantList out;
    for (const QString &key : names) {
        QVariantMap m;
        m.insert(QStringLiteral("key"), key);
        m.insert(QStringLiteral("name"), key.isEmpty() ? tr("Ohne Track") : key);
        m.insert(QStringLiteral("color"), colors.value(key));
        m.insert(QStringLiteral("count"), counts.value(key));
        m.insert(QStringLiteral("hidden"), m_hiddenTracks.contains(key));
        out << m;
    }
    return out;
}

bool ScheduleModel::passesFilters(int si) const
{
    if (!RecordingStatus::visibleIn(m_mode, m_status.at(si), m_hideUnknown))
        return false;
    return m_hiddenTracks.isEmpty() || !m_hiddenTracks.contains(m_trackName.at(si));
}

QVariantMap ScheduleModel::sessionDetails(const QString &guid) const
{
    QVariantMap m;
    for (int si = 0; si < m_schedule.sessions.size(); ++si) {
        if (m_schedule.sessions.at(si).guid != guid)
            continue;
        const QHash<int, QByteArray> names = roleNames();
        for (auto it = names.constBegin(); it != names.constEnd(); ++it)
            m.insert(QString::fromLatin1(it.value()), valueFor(si, it.key()));
        // Nur für die Detailseite, nicht als Rolle: als StyledText aufbereitet
        const Session &s = m_schedule.sessions.at(si);
        const QString description = s.descriptionFor(QLocale().name().left(2));
        const bool abstractRepeated = !s.abstract.isEmpty()
            && description.simplified().startsWith(s.abstract.simplified());
        m.insert(QStringLiteral("abstractText"),
                 abstractRepeated ? QString() : RichText::fromMarkdown(s.abstract));
        m.insert(QStringLiteral("descriptionText"), RichText::fromMarkdown(description));
        break;
    }
    return m;
}

QVariantMap ScheduleModel::matrix(int dayIndex) const
{
    // Spalten in der Reihenfolge des Fahrplans (Hauptsäle zuerst), nur Räume mit Sessions.
    QHash<QString, int> roomOrder;
    for (int i = 0; i < m_schedule.rooms.size(); ++i)
        roomOrder.insert(m_schedule.rooms.at(i).guid, i);

    QVector<int> picked;
    QSet<QString> usedRooms;
    for (int si : m_sorted) {
        const Session &s = m_schedule.sessions.at(si);
        if (m_sessionDay.at(si) != dayIndex || s.startUtc < 0 || s.roomGuid.isEmpty())
            continue;
        if (!passesFilters(si))
            continue;
        picked.append(si);
        usedRooms.insert(s.roomGuid);
    }
    QStringList roomGuids;
    for (const QString &g : usedRooms)
        roomGuids << g;
    std::sort(roomGuids.begin(), roomGuids.end(), [&roomOrder](const QString &a, const QString &b) {
        return roomOrder.value(a, 1 << 20) < roomOrder.value(b, 1 << 20);
    });
    QHash<QString, int> column;
    QVariantList rooms;
    for (const QString &g : roomGuids) {
        column.insert(g, rooms.size());
        const Room *room = m_schedule.roomByGuid(g);
        QVariantMap r;
        r.insert(QStringLiteral("guid"), g);
        r.insert(QStringLiteral("name"), room ? room->name : g);
        rooms << r;
    }

    qint64 first = -1;
    qint64 last = -1;
    QVariantList sessions;
    for (int si : picked) {
        const Session &s = m_schedule.sessions.at(si);
        const qint64 end = s.endUtc > s.startUtc ? s.endUtc : s.startUtc + 15 * 60;
        if (first < 0 || s.startUtc < first)
            first = s.startUtc;
        if (end > last)
            last = end;
        QVariantMap m;
        m.insert(QStringLiteral("guid"), s.guid);
        m.insert(QStringLiteral("title"), s.title);
        m.insert(QStringLiteral("room"), column.value(s.roomGuid));
        m.insert(QStringLiteral("startUtc"), double(s.startUtc));
        m.insert(QStringLiteral("endUtc"), double(end));
        m.insert(QStringLiteral("trackColor"), m_trackColor.at(si));
        m.insert(QStringLiteral("marked"), m_marked.contains(s.guid));
        m.insert(QStringLiteral("state"), s.state);
        m.insert(QStringLiteral("startTime"), valueFor(si, StartTimeRole));
        m.insert(QStringLiteral("endTime"), valueFor(si, EndTimeRole));
        m.insert(QStringLiteral("persons"), valueFor(si, PersonsRole));
        sessions << m;
    }

    QVariantMap out;
    out.insert(QStringLiteral("rooms"), rooms);
    out.insert(QStringLiteral("sessions"), sessions);
    out.insert(QStringLiteral("startUtc"), double(first));
    out.insert(QStringLiteral("endUtc"), double(last));
    // Volle Stunde in Ortszeit als Raster-Anfang
    qint64 gridStart = first;
    if (first >= 0) {
        QDateTime dt = QDateTime::fromMSecsSinceEpoch(first * 1000, m_zone);
        dt.setTime(QTime(dt.time().hour(), 0));
        gridStart = dt.toMSecsSinceEpoch() / 1000;
    }
    out.insert(QStringLiteral("gridStartUtc"), double(gridStart));
    // Beschriftung der Stunden in Ortszeit der Veranstaltung
    QVariantList hours;
    for (qint64 t = gridStart; first >= 0 && t < last; t += 3600)
        hours << QDateTime::fromMSecsSinceEpoch(t * 1000, m_zone).toString(QStringLiteral("HH:mm"));
    out.insert(QStringLiteral("hours"), hours);
    return out;
}

void ScheduleModel::setGhosts(const QVector<Session> &ghosts)
{
    m_ghosts = ghosts;
    if (!m_onlyMarked)
        return;
    Schedule base = m_schedule;
    base.sessions.erase(std::remove_if(base.sessions.begin(), base.sessions.end(),
                                       [](const Session &s) { return s.state == QLatin1String("REMOVED"); }),
                        base.sessions.end());
    setSchedule(base);
}

void ScheduleModel::setProgress(const QHash<QString, ProgressEntry> &progress)
{
    const QVector<int> sectionsBefore = m_onlyMarked ? sectionSnapshot() : QVector<int>();
    m_progress = progress;
    updateSummary();
    if (m_onlyMarked) {
        refreshRows(sectionsBefore);
        return;
    }
    if (!m_visible.isEmpty())
        emit dataChanged(index(0), index(m_visible.size() - 1),
                         QVector<int>() << ProgressRole << WatchedRole << RemainingMinutesRole << ResumeMsRole);
}

void ScheduleModel::updateProgress(const QString &guid, const ProgressEntry &entry)
{
    const QVector<int> sectionsBefore = m_onlyMarked ? sectionSnapshot() : QVector<int>();
    m_progress.insert(guid, entry);
    updateSummary();
    if (m_onlyMarked) {
        refreshRows(sectionsBefore);
        return;
    }
    for (int row = 0; row < m_visible.size(); ++row) {
        if (m_schedule.sessions.at(m_visible.at(row)).guid == guid) {
            emit dataChanged(index(row), index(row),
                             QVector<int>() << ProgressRole << WatchedRole << RemainingMinutesRole << ResumeMsRole);
            break;
        }
    }
}

void ScheduleModel::setWatchedThreshold(double percent)
{
    if (qFuzzyCompare(percent, m_threshold))
        return;
    const QVector<int> sectionsBefore = m_onlyMarked ? sectionSnapshot() : QVector<int>();
    m_threshold = percent;
    updateSummary();
    if (m_onlyMarked) {
        refreshRows(sectionsBefore);
        return;
    }
    if (!m_visible.isEmpty())
        emit dataChanged(index(0), index(m_visible.size() - 1),
                         QVector<int>() << ProgressRole << WatchedRole << RemainingMinutesRole << ResumeMsRole);
}

void ScheduleModel::updateSummary()
{
    int count = 0;
    int watchedCount = 0;
    qint64 totalMs = 0;
    qint64 doneMs = 0;
    for (int si : m_visible) {
        const Session &s = m_schedule.sessions.at(si);
        if (!m_recordings.contains(s.guid))
            continue;
        const ProgressEntry p = m_progress.value(s.guid);
        // Noch nie geöffnet: Länge laut Fahrplan
        qint64 duration = p.durationMs > 0 ? p.durationMs
                        : (s.endUtc > s.startUtc ? (s.endUtc - s.startUtc) * 1000 : 0);
        ++count;
        totalMs += duration;
        if (Progress::state(p, m_threshold) == Progress::Watched) {
            ++watchedCount;
            doneMs += duration;
        } else {
            doneMs += qMin(p.positionMs, duration);
        }
    }
    QVariantMap m;
    m.insert(QStringLiteral("count"), count);
    m.insert(QStringLiteral("watchedCount"), watchedCount);
    m.insert(QStringLiteral("fraction"), totalMs > 0 ? double(doneMs) / double(totalMs) : 0.0);
    m.insert(QStringLiteral("remainingMinutes"), int((qMax<qint64>(0, totalMs - doneMs) + 59999) / 60000));
    if (m != m_summary) {
        m_summary = m;
        emit recordingSummaryChanged();
    }
}

void ScheduleModel::setNow(double utc)
{
    const qint64 n = qint64(utc);
    if (n == m_now)
        return;
    // Auch neu aufbauen, wenn nur der Bereich wechselt (Demnächst → Läuft jetzt), sonst
    // bleibt der Abschnittskopf der Liste stehen. Stand vor dem Umstellen der Zeit merken.
    const QVector<int> before = m_visible;
    const QVector<int> sectionsBefore = m_onlyMarked ? sectionSnapshot() : QVector<int>();
    m_now = n;
    emit nowChanged();
    if (!m_onlyMarked)
        return;
    filter();
    if (m_visible != before || sectionSnapshot() != sectionsBefore) {
        beginResetModel();
        endResetModel();
        emit countChanged();
    }
}

QVector<int> ScheduleModel::sectionSnapshot() const
{
    QVector<int> out;
    out.reserve(m_visible.size());
    for (int i : m_visible)
        out.append(watchSection(i));
    return out;
}

void ScheduleModel::refreshRows(const QVector<int> &sectionsBefore)
{
    const QVector<int> before = m_visible;
    filter();
    if (m_visible == before && sectionSnapshot() == sectionsBefore) {
        if (!m_visible.isEmpty())
            emit dataChanged(index(0), index(m_visible.size() - 1),
                             QVector<int>() << ProgressRole << WatchedRole << RemainingMinutesRole << ResumeMsRole
                                            << WatchSectionRole);
        return;
    }
    beginResetModel();
    endResetModel();
    emit countChanged();
}

ScheduleModel::WatchSection ScheduleModel::watchSection(int si) const
{
    const Session &s = m_schedule.sessions.at(si);
    const ProgressEntry p = m_progress.value(s.guid);
    if (Progress::state(p, m_threshold) == Progress::Watched)
        return Watched;
    if (m_recordings.contains(s.guid))
        return Progress::state(p, m_threshold) == Progress::InProgress ? ContinueWatching : ReadyToWatch;
    const qint64 now = m_now > 0 ? m_now : QDateTime::currentMSecsSinceEpoch() / 1000;
    const qint64 end = s.endUtc >= 0 ? s.endUtc : s.startUtc;
    if (s.startUtc > now)
        return Upcoming;
    if (end > now)
        return Running;
    return si < m_status.size() && m_status.at(si) == RecordingStatus::No ? Past : AwaitingRecording;
}

QString ScheduleModel::watchSectionName(WatchSection section)
{
    switch (section) {
    case Running: return QCoreApplication::translate("Watchlist", "Läuft jetzt");
    case Upcoming: return QCoreApplication::translate("Watchlist", "Demnächst");
    case ContinueWatching: return QCoreApplication::translate("Watchlist", "Weiterschauen");
    case ReadyToWatch: return QCoreApplication::translate("Watchlist", "Bereit zum Ansehen");
    case AwaitingRecording: return QCoreApplication::translate("Watchlist", "Wartet auf Aufzeichnung");
    case Past: return QCoreApplication::translate("Watchlist", "Vorbei, ohne Aufzeichnung");
    case Watched: return QCoreApplication::translate("Watchlist", "Gesehen");
    }
    return QString();
}

QVariantList ScheduleModel::coverItems(double nowUtc, int max) const
{
    const qint64 now = qint64(nowUtc);
    QVariantList running;
    QVariantList upcoming;
    for (int i : m_sorted) {
        const Session &s = m_schedule.sessions.at(i);
        if (m_onlyMarked ? !m_marked.contains(s.guid) : !passesFilters(i))
            continue;
        if (s.state == QLatin1String("CANCELED") || s.state == QLatin1String("DELETED")
            || s.state == QLatin1String("REMOVED") || !s.movedToSlug.isEmpty()
            || s.title.contains(QLatin1String("(moved event)"), Qt::CaseInsensitive))
            continue;
        const qint64 end = s.endUtc >= 0 ? s.endUtc : s.startUtc;
        if (end <= now)
            continue;
        QVariantMap m;
        m.insert(QStringLiteral("guid"), s.guid);
        m.insert(QStringLiteral("title"), s.title);
        m.insert(QStringLiteral("room"), valueFor(i, RoomRole));
        m.insert(QStringLiteral("day"), valueFor(i, DayRole));
        m.insert(QStringLiteral("startTime"), valueFor(i, StartTimeRole));
        const bool isRunning = s.startUtc <= now;
        m.insert(QStringLiteral("running"), isRunning);
        if (isRunning)
            running.append(m);
        else if (upcoming.size() < max)
            upcoming.append(m);
    }
    QVariantList out = running.mid(0, max);
    for (int i = 0; i < upcoming.size() && out.size() < max; ++i)
        out.append(upcoming.at(i));
    return out;
}
