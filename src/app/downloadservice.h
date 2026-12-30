// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QFile>
#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QTimer>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>

class QNetworkAccessManager;
class QNetworkReply;
class RecordingRepository;

// Downloads von Aufzeichnungen (ADR-013): privat unter <dataDir>/downloads, eine Datei je guid
// (<guid>.mp4 oder <guid>.mp3), dazu index.json mit Titel, Qualität und Sprache.
// Immer nur ein Download gleichzeitig, weitere warten. Die Datei entsteht als <guid>.part
// und wird erst nach vollständigem Empfang umbenannt; Reste werden beim Start gelöscht.
class DownloadService : public QObject
{
    Q_OBJECT
    // "hd", "sd" oder "audio"
    Q_PROPERTY(QString quality READ quality WRITE setQuality NOTIFY qualityChanged)
    // Zählt bei jeder Änderung hoch: Bindungen in QML hängen sich daran
    Q_PROPERTY(int revision READ revision NOTIFY changed)
    Q_PROPERTY(bool active READ active NOTIFY changed)
    Q_PROPERTY(int count READ count NOTIFY changed)
    // Nur bei neuen, fertigen oder entfernten Einträgen neu, nicht bei jedem Prozent:
    // Sonst baut die Liste ständig neu auf und schließt offene Kontextmenüs.
    Q_PROPERTY(QVariantList items READ items NOTIFY itemsChanged)

public:
    DownloadService(QNetworkAccessManager *nam, const QString &dir, RecordingRepository *recordings,
                    QObject *parent = nullptr);

    QString quality() const { return m_quality; }
    void setQuality(const QString &quality);
    int revision() const { return m_revision; }
    bool active() const { return !m_current.isEmpty() || !m_queue.isEmpty(); }
    int count() const { return m_done.size(); }
    QVariantList items() const;

    // Session herunterladen; title wird für die Seite „Downloads“ gespeichert
    Q_INVOKABLE void start(const QString &guid, const QString &title);
    // Laufenden oder wartenden Download abbrechen, Teildatei löschen
    Q_INVOKABLE void cancel(const QString &guid);
    // Fertigen Download löschen
    Q_INVOKABLE void remove(const QString &guid);
    // Stand einer Session: state "", "queued", "loading", "done", "failed"; dazu progress (0..1),
    // bytes, sizeMb, audio, language, usedOriginal, error, title
    Q_INVOKABLE QVariantMap info(const QString &guid) const;
    // file://-Adresse der fertigen Datei, sonst leer
    Q_INVOKABLE QString localUrl(const QString &guid) const;
    // Größe vorab erfragen (MB laut API, in der eingestellten Qualität); Antwort über probed()
    Q_INVOKABLE void probe(const QString &guid);
    Q_INVOKABLE double freeGigabytes() const;
    Q_INVOKABLE double usedGigabytes() const;

signals:
    void qualityChanged();
    void changed();
    void itemsChanged();
    void probed(const QString &guid, int sizeMb, bool audio);
    void finished(const QString &guid, const QString &title);
    void failed(const QString &guid, const QString &title, const QString &error);

private:
    struct Job {
        QString guid;
        QString title;
        QString quality;
        QString language;       // Sprache der Datei, leer = Original
        bool usedOriginal = false;
        bool audio = false;
        int sizeMb = 0;
        qint64 received = 0;
        qint64 total = 0;
        QString file;           // Dateiname im Ordner
    };

    void next();
    void resolve(const QString &guid);
    void fetch(const QUrl &url, int redirects);
    void fail(const QString &error);
    void finishCurrent();
    void loadIndex();
    void saveIndex() const;
    void touch(bool structural = true);
    QString path(const QString &file) const;
    static QJsonObject toJson(const Job &job);
    static Job fromJson(const QString &guid, const QJsonObject &o);

    QNetworkAccessManager *m_nam;
    QString m_dir;
    RecordingRepository *m_recordings;
    QString m_quality = QStringLiteral("hd");
    int m_revision = 0;

    QHash<QString, Job> m_done;
    QHash<QString, Job> m_waiting;   // wartend und laufend
    QStringList m_queue;             // Reihenfolge der wartenden guids
    QHash<QString, QString> m_errors;
    QString m_current;
    QPointer<QNetworkReply> m_reply;
    QFile m_file;
    QTimer m_watchdog;               // Abbruch, wenn die Verbindung hängt
    bool m_cancelled = false;
    bool m_stalled = false;
    int m_lastPercent = -1;
};
