// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QSortFilterProxyModel>

// Seite „Aufzeichnungen“: alle Sessions eines ScheduleModel mit veröffentlichter Aufzeichnung,
// sortiert nach Klickzahl auf media.ccc.de (meistgesehen zuerst) oder nach Beginn (neueste zuerst).
// Rollen wie im ScheduleModel; die Quelle sollte ungefiltert sein (Modus Alle, alle Tage).
class RecordingListModel : public QSortFilterProxyModel
{
    Q_OBJECT
    // "views" (Standard) oder "newest"
    Q_PROPERTY(QString sortOrder READ sortOrder WRITE setSortOrder NOTIFY sortOrderChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    explicit RecordingListModel(QObject *parent = nullptr);

    QString sortOrder() const { return m_byViews ? QStringLiteral("views") : QStringLiteral("newest"); }
    void setSortOrder(const QString &order);
    int count() const { return rowCount(); }

signals:
    void sortOrderChanged();
    void countChanged();

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;
    bool lessThan(const QModelIndex &left, const QModelIndex &right) const override;

private:
    bool m_byViews = true;
};
