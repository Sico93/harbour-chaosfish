// SPDX-License-Identifier: GPL-3.0-or-later
#include "recordingrepository.h"

#include "languages.h"

#include "cacheddownload.h"
#include "voctowebparser.h"

#include <QDebug>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>

RecordingRepository::RecordingRepository(QNetworkAccessManager *nam, const QString &cacheDir,
                                         const QJsonObject &conference, QObject *parent)
    : QObject(parent)
    , m_download(new CachedDownload(nam, cacheDir, QStringLiteral("voctoweb-conference.json"), this))
    , m_nam(nam)
{
    const QString acronym = conference.value(QStringLiteral("voctoweb_acronym")).toString();
    if (!acronym.isEmpty())
        m_download->setUrl(QUrl(QStringLiteral("https://api.media.ccc.de/public/conferences/") + acronym));

    connect(m_download, &CachedDownload::fetched, this, [this](const QByteArray &data) {
        if (apply(data))
            m_download->commit();
        else
            m_download->discard();
    });
    connect(m_download, &CachedDownload::failed, this, [](const QString &error) {
        qWarning() << "media.ccc.de nicht erreichbar:" << error;
    });
}

bool RecordingRepository::apply(const QByteArray &data)
{
    QHash<QString, QString> links;
    QHash<QString, int> views;
    QString error;
    if (!VoctowebParser::parseConference(data, &links, &error, &views)) {
        qWarning() << "media.ccc.de-Antwort nicht lesbar:" << error;
        return false;
    }
    m_links = links;
    emit viewCountsReady(views);
    emit recordingsReady(m_links);
    return true;
}

void RecordingRepository::loadCache()
{
    const QByteArray data = m_download->cached();
    if (!data.isEmpty())
        apply(data);
}

void RecordingRepository::refresh()
{
    if (m_download->url().isValid())
        m_download->fetch();
}

void RecordingRepository::resolve(const QString &guid, const QString &language)
{
    if (guid.isEmpty()) {
        emit resolved(guid, QString(), 0, tr("Keine Session"), QString());
        return;
    }
    QNetworkRequest req(QUrl(QStringLiteral("https://api.media.ccc.de/public/events/") + guid));
    req.setAttribute(QNetworkRequest::FollowRedirectsAttribute, true);
    req.setRawHeader("User-Agent", "harbour-chaosfish/" APP_VERSION);
    QNetworkReply *reply = m_nam->get(req);
    const QString wanted = language.isEmpty() ? m_language
                         : (language == QLatin1String("original") ? QString() : language);
    connect(reply, &QNetworkReply::finished, this, [this, reply, guid, wanted]() {
        reply->deleteLater();
        const int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (code == 404) {
            emit resolved(guid, QString(), 0, tr("Noch keine Aufzeichnung veröffentlicht"), QString());
            return;
        }
        if (reply->error() != QNetworkReply::NoError) {
            emit resolved(guid, QString(), 0, reply->errorString(), QString());
            return;
        }
        EventRecordings e;
        QString error;
        if (!VoctowebParser::parseEvent(reply->readAll(), &e, &error)) {
            emit resolved(guid, QString(), 0, error, QString());
            return;
        }
        bool usedOriginal = false;
        const QString url = e.videoUrl(wanted, &usedOriginal);
        emit resolved(guid, url, e.duration, url.isEmpty() ? tr("Kein abspielbares Video") : QString(),
                      usedOriginal ? tr("Nicht in der Wunschsprache verfügbar, es läuft das Original") : QString());
    });
}

bool RecordingRepository::wantsTranslation(const QString &sessionLanguages) const
{
    return Languages::wantsTranslation(m_language, sessionLanguages.split(QLatin1Char(',')));
}
