// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QQmlNetworkAccessManagerFactory>

// Netzwerk für QML (Vorschaubilder der Livestreams). Qt 5.6 folgt Weiterleitungen nicht von
// selbst, cdn.c3voc.de leitet die Bilder aber per 302 weiter.
class ChaosfishNetworkAccessManager : public QNetworkAccessManager
{
public:
    using QNetworkAccessManager::QNetworkAccessManager;

protected:
    QNetworkReply *createRequest(Operation op, const QNetworkRequest &request, QIODevice *data) override
    {
        QNetworkRequest req(request);
        req.setAttribute(QNetworkRequest::FollowRedirectsAttribute, true);
        req.setRawHeader("User-Agent", "harbour-chaosfish/" APP_VERSION);
        return QNetworkAccessManager::createRequest(op, req, data);
    }
};

class ChaosfishNetworkFactory : public QQmlNetworkAccessManagerFactory
{
public:
    QNetworkAccessManager *create(QObject *parent) override { return new ChaosfishNetworkAccessManager(parent); }
};
