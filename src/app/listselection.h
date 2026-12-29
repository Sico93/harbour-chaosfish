// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "bookmarkstore.h"
#include "schedulemodel.h"

#include <QObject>

// Ansicht einer einzelnen Liste (ADR-015): füttert ein eigenes Watchlist-Model mit den
// guids der gewählten Liste. Bereiche und Fortschritt wie in der Watchlist.
class ListSelection : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString listId READ listId WRITE setListId NOTIFY listIdChanged)

public:
    ListSelection(BookmarkStore *store, ScheduleModel *model, QObject *parent = nullptr)
        : QObject(parent)
        , m_store(store)
        , m_model(model)
    {
        connect(store, &BookmarkStore::listsChanged, this, &ListSelection::refresh);
    }

    QString listId() const { return m_listId; }
    void setListId(const QString &id)
    {
        if (id == m_listId)
            return;
        m_listId = id;
        refresh();
        emit listIdChanged();
    }

public slots:
    void refresh()
    {
        const QSet<QString> guids = m_store->guidsOn(m_listId);
        if (guids != m_shown) {
            m_shown = guids;
            m_model->setMarkedGuids(guids);
        }
    }

signals:
    void listIdChanged();

private:
    BookmarkStore *m_store;
    ScheduleModel *m_model;
    QString m_listId;
    QSet<QString> m_shown;
};
