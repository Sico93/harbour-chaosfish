// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "schedule.h"

#include <QJsonObject>
#include <QObject>
#include <QThread>

class CachedDownload;
class QNetworkAccessManager;

// Parst im Worker-Thread, damit die Oberfläche bei ~4 MB JSON nicht hängt (ADR-002).
class ScheduleParseWorker : public QObject
{
    Q_OBJECT
public slots:
    void parse(const QByteArray &data, bool fromNetwork);
signals:
    void parsed(bool ok, const Schedule &schedule, const QString &error, bool fromNetwork);
};

// Fahrplan einer Veranstaltung: zeigt beim Start den gespeicherten Stand (offline)
// und lädt bei refresh() bedingt nach (ADR-002, ADR-008).
class ScheduleRepository : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged)

public:
    ScheduleRepository(QNetworkAccessManager *nam, const QString &cacheDir, const QJsonObject &conference,
                       QObject *parent = nullptr);
    ~ScheduleRepository() override;

    bool busy() const { return m_busyCount > 0; }
    QString statusText() const { return m_statusText; }

    Q_INVOKABLE void loadCache();
    Q_INVOKABLE void refresh();

signals:
    void busyChanged();
    void statusTextChanged();
    // fromNetwork: frisch geladen; false beim Stand aus dem Cache (zählt nicht als neuer Abruf).
    void scheduleReady(const Schedule &schedule, bool fromNetwork);
    void refreshStarted();
    void requestParse(const QByteArray &data, bool fromNetwork);

private:
    void onParsed(bool ok, const Schedule &schedule, const QString &error, bool fromNetwork);
    void beginWork();
    void endWork();
    void setStatusText(const QString &text);

    CachedDownload *m_download;
    QThread m_thread;
    ScheduleParseWorker *m_worker;
    int m_lastCount = 0;
    int m_busyCount = 0; // Cache-Laden und Abruf können sich überlappen
    QString m_statusText;
};
