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

    // Videodatei einer Session für den Player suchen (/public/events/<guid>, ADR-012).
    // Antwort kommt über resolved(); language leer = Originalsprache.
    Q_INVOKABLE void resolve(const QString &guid, const QString &language = QString());

signals:
    void recordingsReady(const QHash<QString, QString> &links);
    // url leer = keine abspielbare Datei; error beschreibt den Grund.
    void resolved(const QString &guid, const QString &url, int duration, const QString &error);

private:
    bool apply(const QByteArray &data);

    CachedDownload *m_download;
    QNetworkAccessManager *m_nam;
    QHash<QString, QString> m_links;
};
