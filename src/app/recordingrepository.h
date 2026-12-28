// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QHash>
#include <QJsonObject>
#include <QObject>

class CachedDownload;
class QNetworkAccessManager;

// Veröffentlichte Aufzeichnungen der Veranstaltung auf media.ccc.de (ADR-009):
// guid -> Link auf die Seite der Aufzeichnung. Ohne Meldung, nur als Stand in der Liste.
class RecordingRepository : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY recordingsReady)
    // Wunschsprache für Aufzeichnungen als ISO 639-2 ("deu", "eng"); leer = Original (ADR-012)
    Q_PROPERTY(QString preferredLanguage READ preferredLanguage WRITE setPreferredLanguage NOTIFY preferredLanguageChanged)

public:
    RecordingRepository(QNetworkAccessManager *nam, const QString &cacheDir, const QJsonObject &conference,
                        QObject *parent = nullptr);

    int count() const { return m_links.size(); }
    QString preferredLanguage() const { return m_language; }
    void setPreferredLanguage(const QString &language)
    {
        if (language == m_language)
            return;
        m_language = language;
        emit preferredLanguageChanged();
    }

    Q_INVOKABLE void loadCache();
    Q_INVOKABLE void refresh();

    // Videodatei einer Session für den Player suchen (/public/events/<guid>, ADR-012).
    // Antwort kommt über resolved(); language leer = preferredLanguage, "original" = Originalsprache.
    Q_INVOKABLE void resolve(const QString &guid, const QString &language = QString());
    // Livestream: Übersetzung starten? sessionLanguages wie im Model, z. B. "de, en" (ADR-012)
    Q_INVOKABLE bool wantsTranslation(const QString &sessionLanguages) const;

signals:
    void recordingsReady(const QHash<QString, QString> &links);
    // guid -> Klickzahl auf media.ccc.de; kommt vor recordingsReady
    void viewCountsReady(const QHash<QString, int> &viewCounts);
    // url leer = keine abspielbare Datei; error beschreibt den Grund.
    // note: Hinweis für den Player, z. B. dass die Wunschsprache fehlt und das Original läuft.
    void resolved(const QString &guid, const QString &url, int duration, const QString &error, const QString &note);
    void preferredLanguageChanged();

private:
    bool apply(const QByteArray &data);

    CachedDownload *m_download;
    QNetworkAccessManager *m_nam;
    QHash<QString, QString> m_links;
    QString m_language;
};
