// SPDX-License-Identifier: GPL-3.0-or-later
#include "schedulerepository.h"

#include "schedulemodel.h"
#include "scheduleparser.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QLocale>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSaveFile>
#include <QStandardPaths>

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

void ScheduleParseWorker::parse(const QByteArray &data, bool fromNetwork)
{
    Schedule s;
    QString error;
    const bool ok = ScheduleParser::parseV2(data, &s, &error);
    emit parsed(ok, s, error, fromNetwork);
}

ScheduleRepository::ScheduleRepository(ScheduleModel *model, const QJsonObject &conference, QObject *parent)
    : QObject(parent)
    , m_model(model)
    , m_conference(conference)
    , m_nam(new QNetworkAccessManager(this))
    , m_worker(new ScheduleParseWorker)
{
    qRegisterMetaType<Schedule>("Schedule");
    m_worker->moveToThread(&m_thread);
    connect(&m_thread, &QThread::finished, m_worker, &QObject::deleteLater);
    connect(this, &ScheduleRepository::requestParse, m_worker, &ScheduleParseWorker::parse);
    connect(m_worker, &ScheduleParseWorker::parsed, this, &ScheduleRepository::onParsed);
    connect(m_nam, &QNetworkAccessManager::finished, this, &ScheduleRepository::onReplyFinished);
    m_thread.start();
}

ScheduleRepository::~ScheduleRepository()
{
    m_thread.quit();
    m_thread.wait();
}

QString ScheduleRepository::cacheDir() const
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
        + QLatin1Char('/') + m_conference.value(QStringLiteral("id")).toString();
    QDir().mkpath(dir);
    return dir;
}

void ScheduleRepository::loadCache()
{
    const QByteArray data = readFile(cacheDir() + QStringLiteral("/schedule.v2.json"));
    if (data.isEmpty())
        return;
    beginWork();
    emit requestParse(data, false);
}

void ScheduleRepository::refresh()
{
    const QUrl url(m_conference.value(QStringLiteral("schedule_v2")).toString());
    if (!url.isValid())
        return;
    QNetworkRequest req(url);
    req.setAttribute(QNetworkRequest::FollowRedirectsAttribute, true);
    req.setRawHeader("User-Agent", "harbour-chaosfish/" APP_VERSION);
    // Nur bedingt abfragen, wenn ein gespeicherter Stand existiert.
    if (QFile::exists(cacheDir() + QStringLiteral("/schedule.v2.json"))) {
        const QByteArray etag = readFile(cacheDir() + QStringLiteral("/etag")).trimmed();
        const QByteArray lastModified = readFile(cacheDir() + QStringLiteral("/last-modified")).trimmed();
        if (!etag.isEmpty())
            req.setRawHeader("If-None-Match", etag);
        if (!lastModified.isEmpty())
            req.setRawHeader("If-Modified-Since", lastModified);
    }
    beginWork();
    setStatusText(tr("Lade Fahrplan …"));
    m_nam->get(req);
}

void ScheduleRepository::onReplyFinished(QNetworkReply *reply)
{
    reply->deleteLater();
    const int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (reply->error() != QNetworkReply::NoError && code != 304) {
        endWork();
        setStatusText(tr("Fehler: %1").arg(reply->errorString()));
        return;
    }
    if (code == 304) {
        endWork();
        setStatusText(tr("Aktuell, geprüft %1").arg(QLocale().toString(QTime::currentTime(), QStringLiteral("HH:mm"))));
        return;
    }
    m_pendingData = reply->readAll();
    m_pendingEtag = reply->rawHeader("ETag");
    m_pendingLastModified = reply->rawHeader("Last-Modified");
    emit requestParse(m_pendingData, true);
}

void ScheduleRepository::onParsed(bool ok, const Schedule &schedule, const QString &error, bool fromNetwork)
{
    endWork();
    if (!ok) {
        // Bei fehlerhaftem Abruf bleibt der alte Stand sichtbar und gespeichert.
        setStatusText(tr("Fahrplan nicht lesbar: %1").arg(error));
        m_pendingData.clear();
        return;
    }
    // Plausibilitätsprüfung aus ADR-008: fehlen plötzlich > 20 % der Sessions, verwerfen.
    const int before = m_model->totalCount();
    if (fromNetwork && before > 0 && schedule.sessions.size() < before * 8 / 10) {
        setStatusText(tr("Abruf verworfen: nur %1 statt %2 Einträge").arg(schedule.sessions.size()).arg(before));
        m_pendingData.clear();
        return;
    }
    m_model->setSchedule(schedule);
    if (fromNetwork) {
        const QString dir = cacheDir();
        writeFile(dir + QStringLiteral("/schedule.v2.json"), m_pendingData);
        writeFile(dir + QStringLiteral("/etag"), m_pendingEtag);
        writeFile(dir + QStringLiteral("/last-modified"), m_pendingLastModified);
        m_pendingData.clear();
        setStatusText(tr("Aktualisiert %1").arg(QLocale().toString(QTime::currentTime(), QStringLiteral("HH:mm"))));
    } else {
        setStatusText(tr("Gespeicherter Stand"));
    }
}

void ScheduleRepository::beginWork()
{
    if (m_busyCount++ == 0)
        emit busyChanged();
}

void ScheduleRepository::endWork()
{
    if (m_busyCount > 0 && --m_busyCount == 0)
        emit busyChanged();
}

void ScheduleRepository::setStatusText(const QString &text)
{
    if (text == m_statusText)
        return;
    m_statusText = text;
    emit statusTextChanged();
}
