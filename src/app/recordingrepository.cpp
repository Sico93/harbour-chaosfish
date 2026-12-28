// SPDX-License-Identifier: GPL-3.0-or-later
#include "recordingrepository.h"

#include "cacheddownload.h"
#include "voctowebparser.h"

#include <QDebug>

RecordingRepository::RecordingRepository(QNetworkAccessManager *nam, const QString &cacheDir,
                                         const QJsonObject &conference, QObject *parent)
    : QObject(parent)
    , m_download(new CachedDownload(nam, cacheDir, QStringLiteral("voctoweb-conference.json"), this))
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
    QString error;
    if (!VoctowebParser::parseConference(data, &links, &error)) {
        qWarning() << "media.ccc.de-Antwort nicht lesbar:" << error;
        return false;
    }
    m_links = links;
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
