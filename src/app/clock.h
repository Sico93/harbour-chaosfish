// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QDateTime>
#include <QObject>
#include <QTimer>

// Gemeinsame Uhr für „läuft gerade“ in Fahrplan, Matrix und Details.
// Tickt alle 30 Sekunden, damit nicht jede Zeile einen eigenen Timer braucht.
class Clock : public QObject
{
    Q_OBJECT
    Q_PROPERTY(double now READ now NOTIFY tick)

public:
    explicit Clock(QObject *parent = nullptr)
        : QObject(parent)
    {
        m_timer.setInterval(30 * 1000);
        connect(&m_timer, &QTimer::timeout, this, &Clock::tick);
        m_timer.start();
    }

    double now() const { return QDateTime::currentMSecsSinceEpoch() / 1000; }

    // Läuft eine Session mit diesen Zeiten gerade?
    Q_INVOKABLE bool isRunning(double startUtc, double endUtc) const
    {
        const double t = now();
        return startUtc > 0 && endUtc > startUtc && t >= startUtc && t < endUtc;
    }

signals:
    void tick();

private:
    QTimer m_timer;
};
