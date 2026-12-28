// SPDX-License-Identifier: GPL-3.0-or-later
#include "voctowebparser.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>

bool VoctowebParser::parseConference(const QByteArray &json, QHash<QString, QString> *links, QString *error)
{
    QJsonParseError pe;
    const QJsonDocument doc = QJsonDocument::fromJson(json, &pe);
    if (pe.error != QJsonParseError::NoError) {
        if (error)
            *error = pe.errorString();
        return false;
    }
    const QJsonValue events = doc.object().value(QLatin1String("events"));
    if (!events.isArray()) {
        if (error)
            *error = QStringLiteral("keine voctoweb-Konferenz (events fehlt)");
        return false;
    }
    QHash<QString, QString> out;
    for (const QJsonValue &ev : events.toArray()) {
        const QJsonObject e = ev.toObject();
        const QString guid = e.value(QLatin1String("guid")).toString();
        QString link = e.value(QLatin1String("frontend_link")).toString();
        if (link.isEmpty()) {
            const QString slug = e.value(QLatin1String("slug")).toString();
            if (!slug.isEmpty())
                link = QStringLiteral("https://media.ccc.de/v/") + slug;
        }
        if (!guid.isEmpty() && !link.isEmpty())
            out.insert(guid, link);
    }
    *links = out;
    return true;
}
