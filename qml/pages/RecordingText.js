// SPDX-License-Identifier: GPL-3.0-or-later
.pragma library

// Texte zum Aufzeichnungsstatus (ADR-003). "YES" heißt ohne vorliegende Aufzeichnung nur "voraussichtlich".
function label(status, mediaUrl, state) {
    if (state === "REMOVED")
        return qsTr("nicht mehr im Fahrplan")
    if (mediaUrl)
        return qsTr("Aufzeichnung auf media.ccc.de")
    if (status === "YES")
        return qsTr("wird voraussichtlich aufgezeichnet")
    if (status === "NO")
        return qsTr("keine Aufzeichnung")
    return qsTr("Aufzeichnung unklar")
}

// Kurzform für die Liste
function shortLabel(status, mediaUrl) {
    if (mediaUrl)
        return "▶ media.ccc.de"
    if (status === "YES")
        return qsTr("Aufzeichnung")
    if (status === "NO")
        return qsTr("keine Aufz.")
    return qsTr("Aufz. unklar")
}
