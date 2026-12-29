// SPDX-License-Identifier: GPL-3.0-or-later
// Gemeinsame Wege zu Details, Livestream und Aufzeichnung für Liste, Matrix und Details.
// Ohne .pragma library: nutzt pageStack, livestreamModel und clock der einbindenden Datei.

function openSession(guid) {
    pageStack.push(Qt.resolvedUrl("SessionPage.qml"), { guid: guid })
}

// Zeile im Livestream-Model für einen Raum mit Video, sonst -1.
function liveRow(roomGuid) {
    var row = livestreamModel.rowForRoom(roomGuid)
    if (row < 0)
        return -1
    return livestreamModel.get(row).videoUrl ? row : -1
}

// Läuft die Session gerade und hat ihr Raum einen Livestream?
function hasLive(startUtc, endUtc, roomGuid, now) {
    return now >= startUtc && now < endUtc && liveRow(roomGuid) >= 0
}

// Übersetzten Livestream nehmen? Nach der Spracheinstellung und der Sprache der laufenden Session (ADR-012).
function wantsTranslation(r) {
    if (!r.translatedVideoUrl || !r.currentGuid)
        return false
    var s = scheduleModel.sessionDetails(r.currentGuid)
    return recordingRepository.wantsTranslation(s.languages || "")
}

function playLive(roomGuid) {
    var row = liveRow(roomGuid)
    if (row < 0)
        return
    var r = livestreamModel.get(row)
    pageStack.push(Qt.resolvedUrl("PlayerPage.qml"), {
        source: wantsTranslation(r) ? r.translatedVideoUrl : r.videoUrl,
        translated: wantsTranslation(r),
        roomSlug: r.slug,
        poster: r.poster
    })
}

function playRecording(guid, title, mediaUrl) {
    pageStack.push(Qt.resolvedUrl("PlayerPage.qml"), {
        live: false,
        guid: guid,
        recordingTitle: title,
        fallbackLink: mediaUrl
    })
}

// Stern (ADR-015): nicht markiert -> Standardliste; nur auf der Standardliste -> herunter;
// sonst von der Standardliste nehmen und die Auswahl „Auf Listen“ öffnen.
function tapStar(guid) {
    if (bookmarkStore.starTapped(guid) === "choose")
        chooseLists(guid)
}

function chooseLists(guid) {
    pageStack.push(Qt.resolvedUrl("ListChooserPage.qml"), { guid: guid })
}
