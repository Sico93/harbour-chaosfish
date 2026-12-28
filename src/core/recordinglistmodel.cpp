// SPDX-License-Identifier: GPL-3.0-or-later
#include "recordinglistmodel.h"

#include "schedulemodel.h"

RecordingListModel::RecordingListModel(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    setDynamicSortFilter(true);
    sort(0);
    connect(this, &QAbstractItemModel::rowsInserted, this, &RecordingListModel::countChanged);
    connect(this, &QAbstractItemModel::rowsRemoved, this, &RecordingListModel::countChanged);
    connect(this, &QAbstractItemModel::modelReset, this, &RecordingListModel::countChanged);
    connect(this, &QAbstractItemModel::layoutChanged, this, &RecordingListModel::countChanged);
}

void RecordingListModel::setSortOrder(const QString &order)
{
    const bool byViews = order != QLatin1String("newest");
    if (byViews == m_byViews)
        return;
    m_byViews = byViews;
    invalidate();
    emit sortOrderChanged();
}

bool RecordingListModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    const QModelIndex idx = sourceModel()->index(sourceRow, 0, sourceParent);
    return !idx.data(ScheduleModel::MediaUrlRole).toString().isEmpty();
}

bool RecordingListModel::lessThan(const QModelIndex &left, const QModelIndex &right) const
{
    if (m_byViews) {
        const int l = left.data(ScheduleModel::ViewCountRole).toInt();
        const int r = right.data(ScheduleModel::ViewCountRole).toInt();
        if (l != r)
            return l > r;
    }
    const qint64 ls = left.data(ScheduleModel::StartUtcRole).toLongLong();
    const qint64 rs = right.data(ScheduleModel::StartUtcRole).toLongLong();
    if (ls != rs)
        return ls > rs;
    return QString::localeAwareCompare(left.data(ScheduleModel::TitleRole).toString(),
                                       right.data(ScheduleModel::TitleRole).toString()) < 0;
}
