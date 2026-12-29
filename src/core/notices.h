// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "recordingstatus.h"
#include "schedule.h"

#include <QHash>
#include <QString>
#include <QTimeZone>
#include <QVector>

// Was die App zu einer markierten Session zuletzt wusste und schon gemeldet hat.
// Liegt in der Tabelle bookmark (src/data), entschieden wird aber hier.
struct SeenState {
    QString title;
    QString roomGuid;
    qint64 startUtc = -1;      // -1 = noch kein Stand (markiert, bevor der Fahrplan da war)
    QString state;             // CANCELED, REMOVED …; IMPORTED = eingelesen, stand nicht im Fahrplan (ADR-015)
    int missingCount = 0;      // so viele Abrufe nacheinander fehlte die guid
    qint64 remindedForUtc = -1;       // Vorwarnung schon gemeldet für diese Startzeit
    qint64 startNotifiedForUtc = -1;  // Startmeldung schon gemeldet für diese Startzeit
};

// Eine Meldung an den Nutzer. Den Text baut die Logik, damit er sich testen lässt.
struct Notice {
    enum Kind { Warning, Start, Change };
    Kind kind = Warning;
    QString guid;
    QString summary;
    QString body;
    bool openLive = false;     // Antippen öffnet den Livestream statt der Details
    QString roomGuid;
    qint64 startUtc = -1;
    QString targetGuid;        // Antippen öffnet diese Session (z. B. die neu angelegte bei „moved event“)
};

// Änderungsmeldungen (ADR-008). Raumänderungen nur im Modus On Event (Nano, 28.12.2026).
namespace ChangeDetector {
struct Result {
    bool hasNotice = false;
    Notice notice;
    SeenState next;            // neuer Vergleichsstand, immer fortschreiben
};
// session = nullptr: guid fehlt im aktuellen Fahrplan.
Result compare(const QString &guid, const Session *session, const SeenState &seen, const Schedule &schedule,
               RecordingStatus::Mode mode, qint64 now, const QTimeZone &zone);
}

// Vorwarnung und Startmeldung (ADR-006).
namespace ReminderPlanner {
// Wie lange nach Beginn eine Startmeldung noch kommt (das Gerät wacht nicht minutengenau auf).
constexpr int StartGraceSeconds = 10 * 60;

struct Result {
    QVector<Notice> notices;
    QHash<QString, SeenState> updated;   // nur geänderte Einträge
    qint64 nextDueUtc = -1;              // nächster Zeitpunkt, an dem etwas fällig wird
};
Result due(const Schedule &schedule, const QHash<QString, SeenState> &marked, RecordingStatus::Mode mode,
           int leadMinutes, qint64 now, const QTimeZone &zone);
// Hat der Raum der Session einen Livestream, der angeboten werden darf?
bool hasStream(const Session &session, const Schedule &schedule);
}
