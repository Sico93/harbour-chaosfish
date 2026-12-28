// SPDX-License-Identifier: GPL-3.0-or-later
.pragma library

// Texte zum Aufzeichnungsstatus (ADR-003). "YES" heißt vor Vorliegen der Aufzeichnung nur "voraussichtlich".
function label(status) {
    if (status === "YES")
        return qsTr("wird voraussichtlich aufgezeichnet")
    if (status === "NO")
        return qsTr("keine Aufzeichnung")
    return qsTr("Aufzeichnung unklar")
}
