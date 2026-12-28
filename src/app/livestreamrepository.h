// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "livestreams.h"

#include <QJsonObject>
#include <QObject>
#include <QTimer>

class CachedDownload;
class QNetworkAccessManager;

// streams/v2.json von streaming.media.ccc.de. Wird nur abgefragt, solange die
// Livestream-Seite sichtbar ist (active), dann jede Minute: „Läuft gerade“ ändert sich ständig.
class LivestreamRepository : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged)
    // Steigt mit jedem Abruf; QML hängt den Wert an die Vorschaubilder, damit sie neu geladen werden.
    Q_PROPERTY(int generation READ generation NOTIFY generationChanged)
    // Für die Über-Seite: letzter erfolgreicher Abruf (Unix-Sekunden, 0 = nie) und letzter Fehler.
    Q_PROPERTY(double lastUpdate READ lastUpdate NOTIFY generationChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY statusTextChanged)
    Q_PROPERTY(int roomCount READ roomCount NOTIFY generationChanged)

public:
    LivestreamRepository(QNetworkAccessManager *nam, const QString &cacheDir, const QJsonObject &conference,
                         QObject *parent = nullptr);

    bool active() const { return m_timer.isActive(); }
    void setActive(bool active);
    bool busy() const { return m_busy; }
    QString statusText() const { return m_statusText; }
    int generation() const { return m_generation; }
    double lastUpdate() const { return m_lastUpdate; }
    QString lastError() const { return m_lastError; }
    int roomCount() const { return m_roomCount; }

    Q_INVOKABLE void loadCache();
    Q_INVOKABLE void refresh();

signals:
    void conferenceReady(const LiveConference &conference);
    void generationChanged();
    void activeChanged();
    void busyChanged();
    void statusTextChanged();

private:
    bool apply(const QByteArray &data);
    void setBusy(bool busy);
    void setStatusText(const QString &text);

    CachedDownload *m_download;
    QString m_slug;
    QTimer m_timer;
    bool m_busy = false;
    QString m_statusText;
    int m_generation = 0;
    double m_lastUpdate = 0;
    QString m_lastError;
    int m_roomCount = 0;
};
