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
