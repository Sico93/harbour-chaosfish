// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QObject>
#include <QSettings>

// Einstellungen, die nur die Oberfläche betreffen; gespeichert in settings.ini.
class UiSettings : public QObject
{
    Q_OBJECT
    // Fahrplan hochkant als Liste, quer als Matrix: Drehen wechselt die Ansicht.
    Q_PROPERTY(bool matrixInLandscape READ matrixInLandscape WRITE setMatrixInLandscape NOTIFY matrixInLandscapeChanged)

public:
    explicit UiSettings(QSettings *settings, QObject *parent = nullptr)
        : QObject(parent)
        , m_settings(settings)
        , m_matrixInLandscape(settings->value(QStringLiteral("matrix_in_landscape"), false).toBool())
    {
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

private:
    QSettings *m_settings;
    bool m_matrixInLandscape;
};
