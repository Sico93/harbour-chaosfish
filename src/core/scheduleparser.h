// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "schedule.h"

#include <QByteArray>

// Parser für Schedule2 (schedule.v2.json), siehe ADR-002.
// Unbekannte Felder, Flags und Statuswerte werden ignoriert.
class ScheduleParser
{
public:
    // Liefert false und füllt *error, wenn die Datei nicht als Schedule2 lesbar ist.
    static bool parseV2(const QByteArray &json, Schedule *out, QString *error);

    // ISO-8601 "YYYY-MM-DDTHH:MM:SS[.fff](Z|±HH:MM)" -> Sekunden seit 1970 UTC, -1 bei Fehler.
    // Eigene Umsetzung, damit das Verhalten nicht von der Qt-Version abhängt (Gerät: Qt 5.6).
    static qint64 parseIsoUtc(const QString &s);
};
