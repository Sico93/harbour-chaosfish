// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "schedule.h"

#include <QJsonObject>
#include <QObject>
#include <QThread>

class QNetworkAccessManager;
class QNetworkReply;
class ScheduleModel;

// Parst im Worker-Thread, damit die Oberfläche bei ~4 MB JSON nicht hängt (ADR-002).
class ScheduleParseWorker : public QObject
{
    Q_OBJECT
public slots:
    void parse(const QByteArray &data, bool fromNetwork);
signals:
    void parsed(bool ok, const Schedule &schedule, const QString &error, bool fromNetwork);
};

// Lädt den Fahrplan einer Veranstaltung, speichert ihn als Datei und zeigt beim Start
// den gespeicherten Stand (offline). Bedingte Abfrage mit ETag/If-Modified-Since (ADR-008).
// Zwischenlösung bis zur SQLite-Datenbank (Datenmodell Abschnitt 10 im Entwurf).
class ScheduleRepository : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged)

public:
    ScheduleRepository(ScheduleModel *model, const QJsonObject &conference, QObject *parent = nullptr);
    ~ScheduleRepository() override;

    bool busy() const { return m_busyCount > 0; }
    QString statusText() const { return m_statusText; }

    Q_INVOKABLE void loadCache();
    Q_INVOKABLE void refresh();

signals:
    void busyChanged();
    void statusTextChanged();
    void requestParse(const QByteArray &data, bool fromNetwork);

private:
    void onReplyFinished(QNetworkReply *reply);
    void onParsed(bool ok, const Schedule &schedule, const QString &error, bool fromNetwork);
    void beginWork();
    void endWork();
    void setStatusText(const QString &text);
    QString cacheDir() const;

    ScheduleModel *m_model;
    QJsonObject m_conference;
    QNetworkAccessManager *m_nam;
    QThread m_thread;
    ScheduleParseWorker *m_worker;
    QByteArray m_pendingData;
    QByteArray m_pendingEtag;
    QByteArray m_pendingLastModified;
    int m_busyCount = 0; // Cache-Laden und Abruf können sich überlappen
    QString m_statusText;
};
