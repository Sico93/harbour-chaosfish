// SPDX-License-Identifier: GPL-3.0-or-later
#include "languages.h"

QString Languages::toShort(const QString &iso639_2)
{
    if (iso639_2 == QLatin1String("deu") || iso639_2 == QLatin1String("ger"))
        return QStringLiteral("de");
    if (iso639_2 == QLatin1String("eng"))
        return QStringLiteral("en");
    if (iso639_2 == QLatin1String("spa"))
        return QStringLiteral("es");
    if (iso639_2 == QLatin1String("fra") || iso639_2 == QLatin1String("fre"))
        return QStringLiteral("fr");
    return iso639_2.left(2);
}

bool Languages::wantsTranslation(const QString &preferred, const QStringList &sessionLanguages)
{
    if (preferred.isEmpty())
        return false;
    QStringList langs;
    for (const QString &l : sessionLanguages) {
        const QString t = l.trimmed().toLower();
        if (!t.isEmpty())
            langs << t.left(2);
    }
    if (langs.isEmpty())
        return false;
    return !langs.contains(toShort(preferred));
}
