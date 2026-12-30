// SPDX-License-Identifier: GPL-3.0-or-later
#include "schedulerepository.h"

#include "cacheddownload.h"
#include "scheduleparser.h"

#include <QLocale>
#include <QTime>

void ScheduleParseWorker::parse(const QByteArray &data, bool fromNetwork)
{
    Schedule s;
    QString error;
    const bool ok = ScheduleParser::parseV2(data, &s, &error);
    emit parsed(ok, s, error, fromNetwork);
}

ScheduleRepository::ScheduleRepository(QNetworkAccessManager *nam, const QString &cacheDir,
                                       const QJsonObject &conference, QObject *parent)
    : QObject(parent)
    , m_download(new CachedDownload(nam, cacheDir, QStringLiteral("schedule.v2.json"), this))
    , m_worker(new ScheduleParseWorker)
{
    qRegisterMetaType<Schedule>("Schedule");
    m_download->setUrl(QUrl(conference.value(QStringLiteral("schedule_v2")).toString()));

    m_worker->moveToThread(&m_thread);
    connect(&m_thread, &QThread::finished, m_worker, &QObject::deleteLater);
    connect(this, &ScheduleRepository::requestParse, m_worker, &ScheduleParseWorker::parse);
    connect(m_worker, &ScheduleParseWorker::parsed, this, &ScheduleRepository::onParsed);

    connect(m_download, &CachedDownload::fetched, this, [this](const QByteArray &data) {
        emit requestParse(data, true);
    });
    connect(m_download, &CachedDownload::notModified, this, [this]() {
        endWork();
        setStatusText(tr("Up to date, checked %1").arg(QLocale().toString(QTime::currentTime(), QStringLiteral("HH:mm"))));
    });
    connect(m_download, &CachedDownload::failed, this, [this](const QString &error) {
        endWork();
        setStatusText(tr("Error: %1").arg(error));
    });
    m_thread.start();
}

ScheduleRepository::~ScheduleRepository()
{
    m_thread.quit();
    m_thread.wait();
}

void ScheduleRepository::loadCache()
{
    const QByteArray data = m_download->cached();
    if (data.isEmpty())
        return;
    beginWork();
    emit requestParse(data, false);
}

void ScheduleRepository::refresh()
{
    beginWork();
    setStatusText(tr("Loading schedule …"));
    emit refreshStarted();
    m_download->fetch();
}

void ScheduleRepository::onParsed(bool ok, const Schedule &schedule, const QString &error, bool fromNetwork)
{
    endWork();
    if (!ok) {
        // Bei fehlerhaftem Abruf bleibt der alte Stand sichtbar und gespeichert.
        setStatusText(tr("Schedule not readable: %1").arg(error));
        m_download->discard();
        return;
    }
    // Plausibilitätsprüfung aus ADR-008: fehlen plötzlich > 20 % der Sessions, verwerfen.
    if (fromNetwork && m_lastCount > 0 && schedule.sessions.size() < m_lastCount * 8 / 10) {
        setStatusText(tr("Download discarded: only %1 instead of %2 entries").arg(schedule.sessions.size()).arg(m_lastCount));
        m_download->discard();
        return;
    }
    m_lastCount = schedule.sessions.size();
    emit scheduleReady(schedule, fromNetwork);
    if (fromNetwork) {
        m_download->commit();
        setStatusText(tr("Updated %1").arg(QLocale().toString(QTime::currentTime(), QStringLiteral("HH:mm"))));
    } else {
        setStatusText(tr("Saved state"));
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
