// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QObject>
#include <QString>

// Was der Player gerade spielt, für das Cover. PlayerPage schreibt hinein,
// das Cover liest und bittet über togglePlayRequested() um Abspielen/Pause.
class NowPlaying : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool active READ active NOTIFY changed)
    Q_PROPERTY(QString title READ title WRITE setTitle NOTIFY changed)
    Q_PROPERTY(QString subtitle READ subtitle WRITE setSubtitle NOTIFY changed)
    Q_PROPERTY(bool playing READ playing WRITE setPlaying NOTIFY changed)
    Q_PROPERTY(bool live READ live WRITE setLive NOTIFY changed)

public:
    explicit NowPlaying(QObject *parent = nullptr) : QObject(parent) {}

    bool active() const { return m_owner != nullptr; }
    QString title() const { return m_title; }
    QString subtitle() const { return m_subtitle; }
    bool playing() const { return m_playing; }
    bool live() const { return m_live; }

    void setTitle(const QString &v) { if (v != m_title) { m_title = v; emit changed(); } }
    void setSubtitle(const QString &v) { if (v != m_subtitle) { m_subtitle = v; emit changed(); } }
    void setPlaying(bool v) { if (v != m_playing) { m_playing = v; emit changed(); } }
    void setLive(bool v) { if (v != m_live) { m_live = v; emit changed(); } }

    // Der zuletzt geöffnete Player gewinnt; release() nur durch denselben.
    Q_INVOKABLE void claim(QObject *owner)
    {
        m_owner = owner;
        emit changed();
    }
    Q_INVOKABLE void release(QObject *owner)
    {
        if (owner != m_owner)
            return;
        m_owner = nullptr;
        m_title.clear();
        m_subtitle.clear();
        m_playing = false;
        emit changed();
    }
    Q_INVOKABLE void requestTogglePlay() { emit togglePlayRequested(); }

signals:
    void changed();
    void togglePlayRequested();

private:
    QObject *m_owner = nullptr;
    QString m_title;
    QString m_subtitle;
    bool m_playing = false;
    bool m_live = false;
};
