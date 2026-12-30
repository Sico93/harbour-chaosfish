// SPDX-License-Identifier: GPL-3.0-or-later
#include "downloadservice.h"

#include "recordingrepository.h"
#include "voctowebparser.h"

#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QStorageInfo>

#include <algorithm>

namespace {
const char IndexFile[] = "index.json";
const int MaxRedirects = 10;
const int StallMs = 60 * 1000;
const qint64 ReserveBytes = 200LL * 1024 * 1024;   // so viel bleibt mindestens frei
}

DownloadService::DownloadService(QNetworkAccessManager *nam, const QString &dir, RecordingRepository *recordings,
                                 QObject *parent)
    : QObject(parent)
    , m_nam(nam)
    , m_dir(dir)
    , m_recordings(recordings)
{
    QDir().mkpath(m_dir);
    m_watchdog.setSingleShot(true);
    m_watchdog.setInterval(StallMs);
    connect(&m_watchdog, &QTimer::timeout, this, [this]() {
        if (m_reply) {
            m_stalled = true;
            m_reply->abort();   // finished() meldet den Fehler
        }
    });
    loadIndex();
}

void DownloadService::setQuality(const QString &quality)
{
    if (quality == m_quality)
        return;
    m_quality = quality;
    emit qualityChanged();
}

QString DownloadService::path(const QString &file) const
{
    return m_dir + QLatin1Char('/') + file;
}

void DownloadService::touch(bool structural)
{
    ++m_revision;
    emit changed();
    if (structural)
        emit itemsChanged();
}

QJsonObject DownloadService::toJson(const Job &job)
{
    QJsonObject o;
    o.insert(QStringLiteral("title"), job.title);
    o.insert(QStringLiteral("quality"), job.quality);
    o.insert(QStringLiteral("language"), job.language);
    o.insert(QStringLiteral("usedOriginal"), job.usedOriginal);
    o.insert(QStringLiteral("audio"), job.audio);
    o.insert(QStringLiteral("sizeMb"), job.sizeMb);
    o.insert(QStringLiteral("bytes"), double(job.received));
    o.insert(QStringLiteral("file"), job.file);
    return o;
}

DownloadService::Job DownloadService::fromJson(const QString &guid, const QJsonObject &o)
{
    Job j;
    j.guid = guid;
    j.title = o.value(QStringLiteral("title")).toString();
    j.quality = o.value(QStringLiteral("quality")).toString();
    j.language = o.value(QStringLiteral("language")).toString();
    j.usedOriginal = o.value(QStringLiteral("usedOriginal")).toBool();
    j.audio = o.value(QStringLiteral("audio")).toBool();
    j.sizeMb = o.value(QStringLiteral("sizeMb")).toInt();
    j.received = qint64(o.value(QStringLiteral("bytes")).toDouble());
    j.total = j.received;
    j.file = o.value(QStringLiteral("file")).toString();
    return j;
}

void DownloadService::loadIndex()
{
    QFile f(path(QLatin1String(IndexFile)));
    if (f.open(QIODevice::ReadOnly)) {
        const QJsonObject root = QJsonDocument::fromJson(f.readAll()).object();
        for (auto it = root.begin(); it != root.end(); ++it) {
            const Job j = fromJson(it.key(), it.value().toObject());
            if (!j.file.isEmpty() && QFileInfo(path(j.file)).isFile())
                m_done.insert(j.guid, j);
        }
    }
    // Abgebrochene Teildateien und Dateien ohne Eintrag belegen nur Platz
    QStringList keep;
    keep << QLatin1String(IndexFile);
    for (const Job &j : m_done)
        keep << j.file;
    for (const QString &name : QDir(m_dir).entryList(QDir::Files)) {
        if (!keep.contains(name))
            QFile::remove(path(name));
    }
    saveIndex();
}

void DownloadService::saveIndex() const
{
    QJsonObject root;
    for (const Job &j : m_done)
        root.insert(j.guid, toJson(j));
    QFile f(path(QLatin1String(IndexFile)));
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        f.write(QJsonDocument(root).toJson(QJsonDocument::Compact));
    else
        qWarning() << "Download-Index nicht schreibbar:" << f.errorString();
}

QVariantMap DownloadService::info(const QString &guid) const
{
    QVariantMap m;
    const Job *j = nullptr;
    QString state;
    if (m_done.contains(guid)) {
        j = &*m_done.constFind(guid);
        state = QStringLiteral("done");
    } else if (m_waiting.contains(guid)) {
        j = &*m_waiting.constFind(guid);
        state = guid == m_current ? QStringLiteral("loading") : QStringLiteral("queued");
    } else if (m_errors.contains(guid)) {
        state = QStringLiteral("failed");
        m.insert(QStringLiteral("error"), m_errors.value(guid));
    }
    m.insert(QStringLiteral("state"), state);
    if (j) {
        m.insert(QStringLiteral("title"), j->title);
        m.insert(QStringLiteral("quality"), j->quality);
        m.insert(QStringLiteral("language"), j->language);
        m.insert(QStringLiteral("usedOriginal"), j->usedOriginal);
        m.insert(QStringLiteral("audio"), j->audio);
        m.insert(QStringLiteral("sizeMb"), j->sizeMb);
        m.insert(QStringLiteral("bytes"), double(j->received));
        m.insert(QStringLiteral("progress"), j->total > 0 ? double(j->received) / double(j->total) : 0.0);
    } else {
        m.insert(QStringLiteral("progress"), 0.0);
    }
    return m;
}

QVariantList DownloadService::items() const
{
    QVariantList out;
    // Laufende und wartende zuerst, in ihrer Reihenfolge; dann die fertigen nach Titel
    if (!m_current.isEmpty()) {
        QVariantMap m = info(m_current);
        m.insert(QStringLiteral("guid"), m_current);
        out << m;
    }
    for (const QString &guid : m_queue) {
        QVariantMap m = info(guid);
        m.insert(QStringLiteral("guid"), guid);
        out << m;
    }
    QList<Job> done = m_done.values();
    std::sort(done.begin(), done.end(), [](const Job &a, const Job &b) {
        return QString::localeAwareCompare(a.title, b.title) < 0;
    });
    for (const Job &j : done) {
        QVariantMap m = info(j.guid);
        m.insert(QStringLiteral("guid"), j.guid);
        out << m;
    }
    return out;
}

QString DownloadService::localUrl(const QString &guid) const
{
    if (!m_done.contains(guid))
        return QString();
    const QString file = path(m_done.value(guid).file);
    return QFileInfo(file).isFile() ? QUrl::fromLocalFile(file).toString() : QString();
}

double DownloadService::freeGigabytes() const
{
    return double(QStorageInfo(m_dir).bytesAvailable()) / (1024.0 * 1024.0 * 1024.0);
}

double DownloadService::usedGigabytes() const
{
    qint64 sum = 0;
    for (const Job &j : m_done)
        sum += QFileInfo(path(j.file)).size();
    return double(sum) / (1024.0 * 1024.0 * 1024.0);
}

void DownloadService::start(const QString &guid, const QString &title)
{
    if (guid.isEmpty() || m_done.contains(guid) || m_waiting.contains(guid))
        return;
    m_errors.remove(guid);
    Job j;
    j.guid = guid;
    j.title = title;
    j.quality = m_quality;
    m_waiting.insert(guid, j);
    m_queue << guid;
    touch();
    next();
}

void DownloadService::cancel(const QString &guid)
{
    if (guid == m_current) {
        m_cancelled = true;
        if (m_reply)
            m_reply->abort();   // finished() räumt auf und startet den nächsten
        return;
    }
    if (m_queue.removeAll(guid) > 0 || m_errors.remove(guid) > 0) {
        m_waiting.remove(guid);
        touch();
    }
}

void DownloadService::remove(const QString &guid)
{
    if (!m_done.contains(guid))
        return;
    QFile::remove(path(m_done.value(guid).file));
    m_done.remove(guid);
    saveIndex();
    touch();
}

void DownloadService::probe(const QString &guid)
{
    if (guid.isEmpty())
        return;
    QNetworkRequest req(QUrl(QStringLiteral("https://api.media.ccc.de/public/events/") + guid));
    req.setAttribute(QNetworkRequest::FollowRedirectsAttribute, true);
    req.setRawHeader("User-Agent", "harbour-chaosfish/" APP_VERSION);
    QNetworkReply *reply = m_nam->get(req);
    const QString quality = m_quality;
    const QString language = m_recordings ? m_recordings->preferredLanguage() : QString();
    connect(reply, &QNetworkReply::finished, this, [this, reply, guid, quality, language]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError)
            return;
        EventRecordings e;
        if (!VoctowebParser::parseEvent(reply->readAll(), &e, nullptr))
            return;
        const Recording r = e.downloadRecording(quality, language);
        if (!r.url.isEmpty())
            emit probed(guid, r.sizeMb, r.isAudio());
    });
}

void DownloadService::next()
{
    if (!m_current.isEmpty() || m_queue.isEmpty())
        return;
    m_current = m_queue.takeFirst();
    m_cancelled = false;
    m_stalled = false;
    m_lastPercent = -1;
    touch();
    resolve(m_current);
}

void DownloadService::resolve(const QString &guid)
{
    QNetworkRequest req(QUrl(QStringLiteral("https://api.media.ccc.de/public/events/") + guid));
    req.setAttribute(QNetworkRequest::FollowRedirectsAttribute, true);
    req.setRawHeader("User-Agent", "harbour-chaosfish/" APP_VERSION);
    m_reply = m_nam->get(req);
    QNetworkReply *reply = m_reply;
    m_watchdog.start();
    connect(reply, &QNetworkReply::finished, this, [this, reply, guid]() {
        reply->deleteLater();
        m_watchdog.stop();
        if (guid != m_current)
            return;
        if (m_cancelled) {
            fail(QString());
            return;
        }
        const int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (code == 404) {
            fail(tr("No recording published yet"));
            return;
        }
        if (reply->error() != QNetworkReply::NoError) {
            fail(m_stalled ? tr("Connection stalled") : reply->errorString());
            return;
        }
        EventRecordings e;
        QString error;
        if (!VoctowebParser::parseEvent(reply->readAll(), &e, &error)) {
            fail(error);
            return;
        }
        Job &j = m_waiting[guid];
        const QString wanted = m_recordings ? m_recordings->preferredLanguage() : QString();
        bool usedOriginal = false;
        const Recording r = e.downloadRecording(j.quality, wanted, &usedOriginal);
        if (r.url.isEmpty()) {
            fail(tr("No file to download"));
            return;
        }
        j.audio = r.isAudio();
        j.sizeMb = r.sizeMb;
        j.usedOriginal = usedOriginal;
        j.language = usedOriginal ? QString() : wanted;
        j.file = guid + (j.audio ? QStringLiteral(".mp3") : QStringLiteral(".mp4"));
        if (r.mimeType == QLatin1String("audio/opus"))
            j.file = guid + QStringLiteral(".opus");
        const qint64 needed = qint64(r.sizeMb) * 1024 * 1024 + ReserveBytes;
        if (QStorageInfo(m_dir).bytesAvailable() < needed) {
            fail(tr("Not enough free storage (%1 MB needed)").arg(r.sizeMb));
            return;
        }
        fetch(QUrl(r.url), 0);
    });
}

// Weiterleitungen selbst auflösen: Qt 5.6 folgt keinem Wechsel von https auf http,
// und die Spiegelserver von media.ccc.de sind nicht alle gleich eingerichtet.
void DownloadService::fetch(const QUrl &url, int redirects)
{
    Job &j = m_waiting[m_current];
    m_file.setFileName(path(j.file + QStringLiteral(".part")));
    if (!m_file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        fail(m_file.errorString());
        return;
    }
    j.received = 0;
    j.total = qint64(j.sizeMb) * 1024 * 1024;

    QNetworkRequest req(url);
    req.setRawHeader("User-Agent", "harbour-chaosfish/" APP_VERSION);
    m_reply = m_nam->get(req);
    QNetworkReply *reply = m_reply;
    reply->setReadBufferSize(1024 * 1024);
    m_watchdog.start();
    const QString guid = m_current;

    auto isRedirect = [reply]() {
        const int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        return code >= 300 && code < 400;
    };
    connect(reply, &QNetworkReply::readyRead, this, [this, reply, guid, isRedirect]() {
        m_watchdog.start();
        if (guid != m_current || isRedirect()) {
            reply->readAll();
            return;
        }
        const QByteArray chunk = reply->readAll();
        if (m_file.write(chunk) != chunk.size()) {
            qWarning() << "Download nicht schreibbar:" << m_file.errorString();
            reply->abort();
            return;
        }
        m_waiting[guid].received += chunk.size();
    });
    connect(reply, &QNetworkReply::downloadProgress, this, [this, guid, isRedirect](qint64, qint64 total) {
        if (guid != m_current || isRedirect())
            return;
        Job &j = m_waiting[guid];
        if (total > 0)
            j.total = total;
        // Nur bei jedem vollen Prozent melden, sonst baut QML bei jedem Paket neu auf
        const int percent = j.total > 0 ? int(100 * j.received / j.total) : 0;
        if (percent != m_lastPercent) {
            m_lastPercent = percent;
            touch(false);
        }
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply, guid, redirects, isRedirect]() {
        reply->deleteLater();
        m_watchdog.stop();
        if (guid != m_current)
            return;
        if (m_cancelled) {
            fail(QString());
            return;
        }
        if (isRedirect()) {
            const QUrl target = reply->url().resolved(
                reply->attribute(QNetworkRequest::RedirectionTargetAttribute).toUrl());
            m_file.close();
            if (redirects >= MaxRedirects || !target.isValid()) {
                fail(tr("Too many redirects"));
                return;
            }
            fetch(target, redirects + 1);
            return;
        }
        if (reply->error() != QNetworkReply::NoError) {
            fail(m_stalled ? tr("Connection stalled") : reply->errorString());
            return;
        }
        m_file.write(reply->readAll());
        finishCurrent();
    });
}

void DownloadService::finishCurrent()
{
    Job j = m_waiting.take(m_current);
    m_file.close();
    const QString target = path(j.file);
    QFile::remove(target);
    if (!QFile::rename(m_file.fileName(), target)) {
        m_waiting.insert(j.guid, j);
        fail(tr("Could not save the file"));
        return;
    }
    m_file.setFileName(QString());
    j.received = j.total = QFileInfo(target).size();
    m_done.insert(j.guid, j);
    saveIndex();
    m_current.clear();
    m_reply = nullptr;
    touch();
    emit finished(j.guid, j.title);
    next();
}

// error leer = abgebrochen, ohne Meldung
void DownloadService::fail(const QString &error)
{
    const QString guid = m_current;
    const Job j = m_waiting.take(guid);
    if (m_file.isOpen())
        m_file.close();
    if (!m_file.fileName().isEmpty())
        QFile::remove(m_file.fileName());
    m_file.setFileName(QString());
    if (!error.isEmpty()) {
        m_errors.insert(guid, error);
        qWarning() << "Download gescheitert:" << guid << error;
    }
    m_current.clear();
    m_reply = nullptr;
    m_cancelled = false;
    touch();
    if (!error.isEmpty())
        emit failed(guid, j.title, error);
    next();
}
