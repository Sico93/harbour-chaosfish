// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QtGlobal>

// Abspielfortschritt einer Aufzeichnung (ADR-005). Livestreams zählen nicht.
struct ProgressEntry {
    qint64 positionMs = 0;
    qint64 durationMs = 0;
    qint64 watchedAt = 0;       // Unix-Sekunden, 0 = nie vollständig gesehen; bleibt als Vermerk
    qint64 lastWatchedAt = 0;

    bool isValid() const { return positionMs > 0 || watchedAt > 0; }
};

namespace Progress {
constexpr qint64 StartedAfterMs = 30 * 1000;   // „begonnen“ ab 30 s
constexpr qint64 ResumeBackMs = 5 * 1000;      // 5 s vor der gespeicherten Stelle fortsetzen
constexpr double DefaultThreshold = 97.5;      // Prozent

// Watched = einmal gesehen und gerade nicht erneut angefangen. Wer eine gesehene Aufzeichnung
// erneut über 30 s hinaus ansieht, ist wieder InProgress (Nano, 28.12.2026); der Vermerk bleibt.
enum State { Unwatched, InProgress, Watched };

// thresholdPercent: eingestellte Schwelle „gilt als gesehen ab“; ab ihr zählt die Stelle als Ende.
State state(const ProgressEntry &e, double thresholdPercent = DefaultThreshold);
// Neuer Stand nach dem Abspielen bis position. Einmal gesehen bleibt gesehen.
ProgressEntry update(const ProgressEntry &e, qint64 positionMs, qint64 durationMs, qint64 now,
                     double thresholdPercent = DefaultThreshold);
// Wo der Player beginnen soll: 0 bei neu oder gesehen.
qint64 resumePosition(const ProgressEntry &e, double thresholdPercent = DefaultThreshold);
// Anteil 0..1 für die Anzeige; gesehen = 1.
double fraction(const ProgressEntry &e, double thresholdPercent = DefaultThreshold);
// Restzeit in ganzen Minuten (aufgerundet), 0 wenn unbekannt oder gesehen.
int remainingMinutes(const ProgressEntry &e, double thresholdPercent = DefaultThreshold);
}
