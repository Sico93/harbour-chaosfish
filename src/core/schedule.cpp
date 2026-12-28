// SPDX-License-Identifier: GPL-3.0-or-later
#include "schedule.h"

const Room *Schedule::roomByGuid(const QString &guid) const
{
    if (guid.isEmpty())
        return nullptr;
    for (const Room &r : rooms) {
        if (r.guid == guid)
            return &r;
    }
    return nullptr;
}

const Track *Schedule::trackBySlug(const QString &slug) const
{
    if (slug.isEmpty())
        return nullptr;
    for (const Track &t : tracks) {
        if (t.slug == slug || t.name == slug)
            return &t;
    }
    return nullptr;
}

int Schedule::dayIndexFor(qint64 utc) const
{
    if (utc < 0)
        return 0;
    for (const Day &d : days) {
        if (utc >= d.startUtc && utc < d.endUtc)
            return d.index;
    }
    return 0;
}

const Session *Schedule::sessionBySlug(const QString &slug) const
{
    if (slug.isEmpty())
        return nullptr;
    for (const Session &s : sessions) {
        if (s.slug == slug)
            return &s;
    }
    return nullptr;
}

QString Session::descriptionFor(const QString &uiLanguage) const
{
    QStringList order;
    order << uiLanguage << languages << QStringLiteral("en") << QString();
    for (const QString &lang : order) {
        const QString text = descriptions.value(lang).trimmed();
        if (!text.isEmpty())
            return text;
    }
    for (auto it = descriptions.constBegin(); it != descriptions.constEnd(); ++it) {
        if (!it.value().trimmed().isEmpty())
            return it.value().trimmed();
    }
    return QString();
}
