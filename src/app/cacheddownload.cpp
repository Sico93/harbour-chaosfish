// SPDX-License-Identifier: GPL-3.0-or-later
#include "cacheddownload.h"

#include <QDir>
#include <QFile>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSaveFile>

namespace {

QByteArray readFile(const QString &path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

bool writeFile(const QString &path, const QByteArray &data)
{
    QSaveFile f(path);
    if (!f.open(QIODevice::WriteOnly))
        return false;
    f.write(data);
    return f.commit();
}

} // namespace

CachedDownload::CachedDownload(QNetworkAccessManager *nam, const QString &dir, const QString &fileName,
                               QObject *parent)
    : QObject(parent)
    , m_nam(nam)
    , m_dir(dir)
    , m_fileName(fileName)
{
    QDir().mkpath(m_dir);
}

QString CachedDownload::path(const QString &suffix) const
{
    return m_dir + QLatin1Char('/') + m_fileName + suffix;
}

bool CachedDownload::hasCache() const
{
    return QFile::exists(path());
}

QByteArray CachedDownload::cached() const
{
    return readFile(path());
}

void CachedDownload::fetch()
{
    if (!m_url.isValid()) {
        emit failed(tr("Keine Adresse konfiguriert"));
        return;
    }
    QNetworkRequest req(m_url);
    req.setAttribute(QNetworkRequest::FollowRedirectsAttribute, true);
    req.setRawHeader("User-Agent", "harbour-chaosfish/" APP_VERSION);
    if (hasCache()) {
        const QByteArray etag = readFile(path(QStringLiteral(".etag"))).trimmed();
        const QByteArray lastModified = readFile(path(QStringLiteral(".last-modified"))).trimmed();
        if (!etag.isEmpty())
            req.setRawHeader("If-None-Match", etag);
        if (!lastModified.isEmpty())
            req.setRawHeader("If-Modified-Since", lastModified);
    }
    QNetworkReply *reply = m_nam->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        const int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (code == 304) {
            emit notModified();
            return;
        }
        if (reply->error() != QNetworkReply::NoError) {
            emit failed(reply->errorString());
            return;
        }
        m_pending = reply->readAll();
        m_pendingEtag = reply->rawHeader("ETag");
        m_pendingLastModified = reply->rawHeader("Last-Modified");
        emit fetched(m_pending);
    });
}

void CachedDownload::commit()
{
    if (m_pending.isEmpty())
        return;
    writeFile(path(), m_pending);
    writeFile(path(QStringLiteral(".etag")), m_pendingEtag);
    writeFile(path(QStringLiteral(".last-modified")), m_pendingLastModified);
    discard();
}

void CachedDownload::discard()
{
    m_pending.clear();
    m_pendingEtag.clear();
    m_pendingLastModified.clear();
}
