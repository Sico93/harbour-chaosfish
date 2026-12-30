// SPDX-License-Identifier: GPL-3.0-or-later
// Texte rund um Downloads (ADR-013) für Detailseite und Seite „Downloads“.
.pragma library

function qualityName(q) {
    if (q === "sd") return qsTr("SD")
    if (q === "audio") return qsTr("Audio only")
    return qsTr("HD")
}

function sizeText(mb) {
    if (!(mb > 0))
        return ""
    if (mb < 1024)
        return qsTr("%1 MB").arg(Math.round(mb))
    return qsTr("%1 GB").arg((mb / 1024).toLocaleString(Qt.locale(), "f", 1))
}

// Zeile unter dem Titel: Stand, Fortschritt oder Qualität und Größe
function statusText(d) {
    if (d.state === "queued")
        return qsTr("Waiting")
    if (d.state === "loading")
        return qsTr("Downloading … %1 %").arg(Math.round((d.progress || 0) * 100))
    if (d.state === "failed")
        return qsTr("Failed: %1").arg(d.error || "")
    if (d.state === "done") {
        var parts = [qualityName(d.quality), sizeText((d.bytes || 0) / (1024 * 1024))]
        if (d.usedOriginal)
            parts.push(qsTr("original language"))
        return parts.join(" · ")
    }
    return ""
}
