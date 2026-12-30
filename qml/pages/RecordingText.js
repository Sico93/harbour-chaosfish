// SPDX-License-Identifier: GPL-3.0-or-later
.pragma library

// Texte zum Aufzeichnungsstatus (ADR-003). "YES" heißt ohne vorliegende Aufzeichnung nur "voraussichtlich".
function label(status, mediaUrl, state) {
    if (state === "REMOVED")
        return qsTr("no longer in the schedule")
    if (mediaUrl)
        return qsTr("Recording on media.ccc.de")
    if (status === "YES")
        return qsTr("expected to be recorded")
    if (status === "NO")
        return qsTr("not recorded")
    return qsTr("recording unclear")
}

// Kurzform für die Liste
function shortLabel(status, mediaUrl) {
    if (mediaUrl)
        return "▶ media.ccc.de"
    if (status === "YES")
        return qsTr("Recording")
    if (status === "NO")
        return qsTr("not rec.")
    return qsTr("rec. unclear")
}
