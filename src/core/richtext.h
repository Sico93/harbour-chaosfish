// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QString>

// Beschreibungen im Fahrplan sind Markdown. Qt 5.6 kennt kein Text.MarkdownText, deshalb hier
// ein kleiner Umbau in das HTML-Subset von Text.StyledText: Absätze, Überschriften (fett),
// Listen (•), **fett**, *kursiv*, `Code` (ohne Hervorhebung), Links und nackte URLs.
// Alles andere bleibt als Text stehen; HTML in der Quelle wird nicht ausgeführt, sondern escaped.
namespace RichText {
QString fromMarkdown(const QString &markdown);
}
