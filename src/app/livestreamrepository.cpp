// SPDX-License-Identifier: GPL-3.0-or-later
#include "livestreamrepository.h"

#include "cacheddownload.h"

#include <QDateTime>
#include <QDebug>

LivestreamRepository::LivestreamRepository(QNetworkAccessManager *nam, const QString &cacheDir,
                                           const QJsonObject &conference, QObject *parent)
    : QObject(parent)
    , m_download(new CachedDownload(nam, cacheDir, QStringLiteral("streams-v2.json"), this))
    , m_slug(conference.value(QStringLiteral("streaming_slug")).toString())
{
    if (!m_slug.isEmpty())
        m_download->setUrl(QUrl(QStringLiteral("https://streaming.media.ccc.de/streams/v2.json")));

    m_timer.setInterval(60 * 1000);
    connect(&m_timer, &QTimer::timeout, this, &LivestreamRepository::refresh);

    connect(m_download, &CachedDownload::fetched, this, [this](const QByteArray &data) {
        setBusy(false);
        if (apply(data)) {
            m_download->commit();
            if (m_roomCount > 0)
                setStatusText(QString());
        } else {
            m_download->discard();
        }
    });
    connect(m_download, &CachedDownload::notModified, this, [this]() {
        setBusy(false);
        setStatusText(QString());
    });
    connect(m_download, &CachedDownload::failed, this, [this](const QString &error) {
        setBusy(false);
        qWarning() << "streaming.media.ccc.de nicht erreichbar:" << error;
        m_lastError = error;
        setStatusText(tr("Not reachable: %1").arg(error));
    });
}

void LivestreamRepository::setActive(bool active)
{
    if (active == m_timer.isActive())
        return;
    if (active) {
        m_timer.start();
        refresh();
    } else {
        m_timer.stop();
    }
    emit activeChanged();
}

bool LivestreamRepository::apply(const QByteArray &data)
{
    LiveConference conference;
    bool found = false;
    QString error;
    if (!LivestreamParser::parse(data, m_slug, &conference, &found, &error)) {
        qWarning() << "streams/v2.json nicht lesbar:" << error;
        m_lastError = error;
        setStatusText(tr("Response not readable: %1").arg(error));
        return false;
    }
    if (!found)
        setStatusText(tr("No livestreams at the moment"));
    m_roomCount = conference.rooms.size();
    m_lastUpdate = QDateTime::currentMSecsSinceEpoch() / 1000;
    m_lastError.clear();
    qDebug() << "Livestreams:" << m_roomCount << "Räume, gefunden:" << found;
    ++m_generation;
    emit generationChanged();
    emit conferenceReady(conference);
    return true;
}

void LivestreamRepository::loadCache()
{
    const QByteArray data = m_download->cached();
    if (!data.isEmpty())
        apply(data);
}

void LivestreamRepository::refresh()
{
    if (!m_download->url().isValid() || m_busy)
        return;
    setBusy(true);
    m_download->fetch();
}

void LivestreamRepository::setBusy(bool busy)
{
    if (busy == m_busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

void LivestreamRepository::setStatusText(const QString &text)
{
    if (text == m_statusText)
        return;
    m_statusText = text;
    emit statusTextChanged();
}
