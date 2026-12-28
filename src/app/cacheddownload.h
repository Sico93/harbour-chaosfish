// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QByteArray>
#include <QObject>
#include <QString>
#include <QUrl>

class QNetworkAccessManager;

// Lädt eine Datei mit bedingter Abfrage (ETag/If-Modified-Since, ADR-008) und hält den
// zuletzt gültigen Stand als Datei vor. Neue Daten werden erst mit commit() gespeichert,
// also nachdem der Aufrufer sie erfolgreich gelesen hat.
class CachedDownload : public QObject
{
    Q_OBJECT
public:
    CachedDownload(QNetworkAccessManager *nam, const QString &dir, const QString &fileName,
                   QObject *parent = nullptr);

    void setUrl(const QUrl &url) { m_url = url; }
    QUrl url() const { return m_url; }
    bool hasCache() const;
    QByteArray cached() const;

    void fetch();
    void commit();  // zuletzt geladene Daten samt ETag speichern
    void discard();

signals:
    void fetched(const QByteArray &data);
    void notModified();
    void failed(const QString &error);

private:
    QString path(const QString &suffix = QString()) const;

    QNetworkAccessManager *m_nam;
    QString m_dir;
    QString m_fileName;
    QUrl m_url;
    QByteArray m_pending;
    QByteArray m_pendingEtag;
    QByteArray m_pendingLastModified;
};
