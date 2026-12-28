// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QByteArray>
#include <QHash>
#include <QString>

// Liest GET https://api.media.ccc.de/public/conferences/<acronym> (ADR-009).
// Ergebnis: guid -> Link auf die Seite der Aufzeichnung (frontend_link).
class VoctowebParser
{
public:
    static bool parseConference(const QByteArray &json, QHash<QString, QString> *links, QString *error);
};
