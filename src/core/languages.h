// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QString>
#include <QStringList>

// Sprachcodes zwischen Einstellung (ISO 639-2, wie voctoweb: "deu", "eng") und Fahrplan
// (ISO 639-1: "de", "en"), ADR-012.
namespace Languages {
QString toShort(const QString &iso639_2);
// Soll der übersetzte Livestream laufen? Nur wenn eine Wunschsprache gesetzt ist, die Session
// eine Sprache angibt und die Wunschsprache nicht darunter ist.
bool wantsTranslation(const QString &preferred, const QStringList &sessionLanguages);
}
