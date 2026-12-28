// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QHash>
#include <QJsonObject>
#include <QObject>

class CachedDownload;
class QNetworkAccessManager;

// Veröffentlichte Aufzeichnungen der Veranstaltung auf media.ccc.de (ADR-009):
// guid -> Link auf die Seite der Aufzeichnung. Ohne Meldung, nur als Stand in der Liste.
class RecordingRepository : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY recordingsReady)

public:
    RecordingRepository(QNetworkAccessManager *nam, const QString &cacheDir, const QJsonObject &conference,
                        QObject *parent = nullptr);

    int count() const { return m_links.size(); }

    Q_INVOKABLE void loadCache();
    Q_INVOKABLE void refresh();

signals:
    void recordingsReady(const QHash<QString, QString> &links);

private:
    bool apply(const QByteArray &data);

    CachedDownload *m_download;
    QHash<QString, QString> m_links;
};
