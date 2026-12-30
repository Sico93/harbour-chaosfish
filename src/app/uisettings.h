// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "language.h"

#include <QObject>
#include <QSettings>
#include <QVariantList>
#include <QVariantMap>

// Einstellungen, die nur die Oberfläche betreffen; gespeichert in settings.ini.
class UiSettings : public QObject
{
    Q_OBJECT
    // Fahrplan hochkant als Liste, quer als Matrix: Drehen wechselt die Ansicht.
    Q_PROPERTY(bool matrixInLandscape READ matrixInLandscape WRITE setMatrixInLandscape NOTIFY matrixInLandscapeChanged)
    // Sprache der Oberfläche (ADR-016): "" = Systemsprache, sonst ein Code aus languages.
    // Gilt ab dem nächsten Start; activeLanguage ist die beim Start geladene.
    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY languageChanged)
    Q_PROPERTY(QString activeLanguage READ activeLanguage CONSTANT)
    Q_PROPERTY(QVariantList languages READ languages CONSTANT)

public:
    explicit UiSettings(QSettings *settings, const QString &i18nDir, const QString &activeLanguage,
                        QObject *parent = nullptr)
        : QObject(parent)
        , m_settings(settings)
        , m_matrixInLandscape(settings->value(QStringLiteral("matrix_in_landscape"), false).toBool())
        , m_language(settings->value(QStringLiteral("language")).toString())
        , m_activeLanguage(activeLanguage)
        , m_codes(Language::available(i18nDir))
    {
    }

    static QString languageSetting(QSettings *settings) { return settings->value(QStringLiteral("language")).toString(); }

    QString language() const { return m_language; }
    void setLanguage(const QString &code)
    {
        if (code == m_language)
            return;
        m_language = code;
        m_settings->setValue(QStringLiteral("language"), code);
        emit languageChanged();
    }
    QString activeLanguage() const { return m_activeLanguage; }

    // [{code, name}] mit dem Namen in der jeweiligen Sprache („Deutsch“, „English“)
    QVariantList languages() const
    {
        QVariantList out;
        for (const QString &code : m_codes) {
            QString name = code == QLatin1String("en") ? QStringLiteral("English") : QLocale(code).nativeLanguageName();
            if (name.isEmpty())
                name = code;
            name[0] = name.at(0).toUpper();
            QVariantMap m;
            m.insert(QStringLiteral("code"), code);
            m.insert(QStringLiteral("name"), name);
            out << m;
        }
        return out;
    }

    bool matrixInLandscape() const { return m_matrixInLandscape; }
    void setMatrixInLandscape(bool on)
    {
        if (on == m_matrixInLandscape)
            return;
        m_matrixInLandscape = on;
        m_settings->setValue(QStringLiteral("matrix_in_landscape"), on);
        emit matrixInLandscapeChanged();
    }

signals:
    void matrixInLandscapeChanged();
    void languageChanged();

private:
    QSettings *m_settings;
    bool m_matrixInLandscape;
    QString m_language;
    QString m_activeLanguage;
    QStringList m_codes;
};
