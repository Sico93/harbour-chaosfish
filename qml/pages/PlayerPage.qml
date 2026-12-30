// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.0
import Sailfish.Silica 1.0
import QtMultimedia 5.0
import Nemo.KeepAlive 1.2

// Player für Livestreams (HLS) und Aufzeichnungen (MP4). Antippen blendet die Bedienung ein und aus.
// Live: Titel kommt laufend aus dem Livestream-Model, damit er beim Wechsel der Session stimmt.
// Aufzeichnung: Die Datei sucht recordingRepository.resolve() (HD, Originalsprache, ADR-012).
Page {
    id: page
    allowedOrientations: Orientation.All
    showNavigationIndicator: controls.visible
    backNavigation: controls.visible

    property string source
    property string roomSlug
    property string poster
    property bool audioOnly: false
    property bool translated: false

    // Aufzeichnung statt Livestream
    property bool live: true
    property string guid
    property string recordingTitle
    property string fallbackLink   // Seite auf media.ccc.de, falls die Wiedergabe scheitert
    property string resolveError
    property bool resolving: !live && source === "" && resolveError === ""

    // Fortschritt nur speichern, wenn wirklich abgespielt wurde: Öffnen und gleich wieder
    // Zurückgehen darf die gespeicherte Stelle nicht mit 0 überschreiben (ADR-005).
    property bool played: false
    property string languageNote   // z. B. Wunschsprache fehlt, Original läuft
    // Aufzeichnung: Sprache dieser Wiedergabe; "" = Einstellung, sonst "original", "deu", "eng"
    property string recordingLanguage: ""
    property bool languageFellBack: false   // Wunschsprache fehlte, es läuft das Original
    property bool offline: false   // heruntergeladene Datei statt Stream (ADR-013)

    function languageName(code) {
        if (code === "deu") return qsTr("German")
        if (code === "eng") return qsTr("English")
        return qsTr("Original")
    }

    // Sprache nur für diese Session wechseln (ADR-012); die Einstellung bleibt.
    function switchLanguage() {
        if (live) {
            translated = !translated
            source = audioOnly ? (translated ? room.translatedAudioUrl : room.audioUrl)
                               : (translated ? room.translatedVideoUrl : room.videoUrl)
            return
        }
        var order = ["original", "deu", "eng"]
        var current = recordingLanguage !== "" ? recordingLanguage
                                               : (recordingRepository.preferredLanguage || "original")
        var next = order[(order.indexOf(current) + 1) % order.length]
        saveProgress()
        // An derselben Stelle weitermachen
        if (player.position > 0) {
            resumeTarget = player.position
            resumeAttempts = 0
            resumePending = true
        }
        recordingLanguage = next
        resolveError = ""
        source = ""
        recordingRepository.resolve(guid, next)
    }

    // Fortsetzen: Ziel beim Öffnen einmal lesen. Solange der Sprung nicht angekommen ist,
    // wird nichts gespeichert, sonst überschriebe 0:10 die alte Stelle.
    property real resumeTarget: 0
    property bool resumePending: resumeTarget > 0
    property int resumeAttempts: 0

    function saveProgress() {
        if (!live && played && !resumePending && player.duration > 0)
            bookmarkStore.saveProgress(guid, player.position, player.duration)
    }

    function tryResume() {
        if (!resumePending || player.playbackState !== MediaPlayer.PlayingState || !player.seekable
                || player.duration <= 0)
            return
        player.seek(resumeTarget)
        resumeCheck.restart()
    }

    function formatTime(ms) {
        var s = Math.floor(ms / 1000)
        var h = Math.floor(s / 3600)
        var m = Math.floor((s % 3600) / 60)
        var sec = s % 60
        return (h > 0 ? h + ":" + (m < 10 ? "0" : "") : "") + m + ":" + (sec < 10 ? "0" : "") + sec
    }

    Connections {
        target: recordingRepository
        onResolved: {
            if (guid !== page.guid || page.live)
                return
            if (url !== "")
                page.source = url
            else
                page.resolveError = error
            page.languageNote = note || ""
            page.languageFellBack = (note || "") !== ""
        }
    }

    property var room: ({})

    function updateRoom() {
        room = livestreamModel.get(livestreamModel.rowForRoom(roomSlug))
    }

    Component.onCompleted: {
        nowPlaying.claim(page)
        if (live)
            updateRoom()
        else {
            resumeTarget = bookmarkStore.resumePosition(guid)
            var local = downloadService.localUrl(guid)
            if (local !== "") {
                // Heruntergeladen: ohne Netz abspielen, Sprache steht mit der Datei fest
                var d = downloadService.info(guid)
                offline = true
                audioOnly = d.audio === true
                recordingLanguage = d.language || "original"
                languageFellBack = d.usedOriginal === true
                source = local
            } else {
                recordingRepository.resolve(guid)
            }
        }
    }

    // GStreamer ignoriert Sprünge, solange die Datei noch lädt: nachprüfen und wiederholen.
    Timer {
        id: resumeCheck
        interval: 1500
        onTriggered: {
            if (!page.resumePending)
                return
            if (player.position >= page.resumeTarget - 3000) {
                page.resumePending = false
            } else if (++page.resumeAttempts >= 6) {
                console.warn("Fortsetzen gescheitert bei", page.resumeTarget)
                page.resumePending = false
            } else {
                page.tryResume()
            }
        }
    }

    Connections {
        target: page.live ? livestreamModel : null
        onDataChanged: page.updateRoom()
        onModelReset: page.updateRoom()
    }

    // Live: Titel aktuell halten, auch während der Wiedergabe (siehe harbour-chaosfish.qml).
    property bool wantsLivestreams: live

    DisplayBlanking {
        preventBlanking: !page.audioOnly && player.playbackState === MediaPlayer.PlayingState
    }

    Rectangle {
        anchors.fill: parent
        color: "black"
    }

    Image {
        anchors.fill: parent
        visible: page.audioOnly
        source: page.poster
        fillMode: Image.PreserveAspectFit
        opacity: 0.6
    }

    MediaPlayer {
        id: player
        source: page.source
        autoPlay: true

        onPlaybackStateChanged: {
            if (playbackState === MediaPlayer.PlayingState) {
                page.played = true
                page.tryResume()
            } else if (playbackState === MediaPlayer.PausedState) {
                page.saveProgress()
            } else if (status === MediaPlayer.EndOfMedia && page.played && !page.live) {
                // Ende erreicht: gesehen. Nach stop() steht die Position auf 0, also Dauer speichern.
                bookmarkStore.saveProgress(page.guid, duration, duration)
                page.played = false
            }
        }
        onSeekableChanged: page.tryResume()
        onDurationChanged: page.tryResume()
        onStatusChanged: if (status === MediaPlayer.Buffered) page.tryResume()
    }

    Timer {
        interval: 10 * 1000
        repeat: true
        running: !page.live && player.playbackState === MediaPlayer.PlayingState
        onTriggered: page.saveProgress()
    }

    Connections {
        target: Qt.application
        onStateChanged: page.saveProgress()   // App in den Hintergrund
    }

    // Medienanzeige auf dem Sperrbildschirm (MPRIS); Fehler dort lassen den Player in Ruhe.
    Loader {
        id: mprisLoader
        source: "MprisControls.qml"
        onLoaded: item.player = player
        onStatusChanged: if (status === Loader.Error) console.warn("MPRIS nicht verfügbar")
    }
    Binding { target: mprisLoader.item; property: "live"; value: page.live; when: mprisLoader.status === Loader.Ready }
    Binding {
        target: mprisLoader.item; property: "title"; when: mprisLoader.status === Loader.Ready
        value: page.live ? (page.room.currentGuid ? page.room.currentTitle : (page.room.name || page.roomSlug))
                         : page.recordingTitle
    }
    Binding {
        target: mprisLoader.item; property: "artist"; when: mprisLoader.status === Loader.Ready
        value: page.live ? (page.room.currentSpeaker || "") : ""
    }
    Binding {
        target: mprisLoader.item; property: "album"; when: mprisLoader.status === Loader.Ready
        value: page.live ? qsTr("Live · %1").arg(page.room.name || page.roomSlug) : qsTr("Recording")
    }
    Binding { target: mprisLoader.item; property: "art"; value: page.poster; when: mprisLoader.status === Loader.Ready }
    Binding { target: mprisLoader.item; property: "position"; value: page.live ? 0 : player.position; when: mprisLoader.status === Loader.Ready }

    VideoOutput {
        anchors.fill: parent
        source: player
        visible: !page.audioOnly
        fillMode: VideoOutput.PreserveAspectFit
    }

    MouseArea {
        anchors.fill: parent
        onClicked: {
            controls.visible = !controls.visible
            hideTimer.restart()
        }
    }

    Timer {
        id: hideTimer
        interval: 4000
        running: player.playbackState === MediaPlayer.PlayingState && controls.visible && !seek.down
        onTriggered: controls.visible = false
    }

    // Hinweis zur Sprache, einige Sekunden sichtbar
    Label {
        id: noteLabel
        anchors { top: parent.top; topMargin: Theme.paddingLarge * 2; horizontalCenter: parent.horizontalCenter }
        width: parent.width - 2 * Theme.horizontalPageMargin
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        text: page.languageNote
        color: Theme.highlightColor
        font.pixelSize: Theme.fontSizeSmall
        visible: text !== "" && noteTimer.running
        Timer { id: noteTimer; interval: 6000 }
        onTextChanged: if (text !== "") noteTimer.restart()
    }

    BusyIndicator {
        anchors.centerIn: parent
        size: BusyIndicatorSize.Large
        running: page.resolving || player.status === MediaPlayer.Loading || player.status === MediaPlayer.Stalled
                 || player.status === MediaPlayer.Buffering && player.playbackState !== MediaPlayer.PlayingState
    }

    Item {
        id: controls
        anchors.fill: parent

        Rectangle {
            anchors { left: parent.left; right: parent.right; top: parent.top }
            height: header.height + Theme.paddingLarge
            gradient: Gradient {
                GradientStop { position: 0; color: Theme.rgba("black", 0.8) }
                GradientStop { position: 1; color: "transparent" }
            }
        }

        Column {
            id: header
            anchors { left: parent.left; right: parent.right; top: parent.top; topMargin: Theme.paddingLarge }
            anchors.leftMargin: Theme.horizontalPageMargin
            anchors.rightMargin: Theme.horizontalPageMargin
            spacing: Theme.paddingSmall

            Label {
                width: parent.width
                text: page.live ? (page.room.name || page.roomSlug) + (page.translated ? " · " + qsTr("Translation") : "")
                                  + (page.audioOnly ? " · " + qsTr("audio only") : "") + " · " + qsTr("live")
                                : (page.offline ? qsTr("Recording · downloaded") : qsTr("Recording"))
                color: Theme.highlightColor
                font.pixelSize: Theme.fontSizeSmall
            }
            Label {
                width: parent.width
                text: page.live ? (page.room.currentGuid ? page.room.currentTitle : "") : page.recordingTitle
                visible: text !== ""
                color: "white"
                wrapMode: Text.Wrap
                maximumLineCount: 2
                elide: Text.ElideRight
                font.pixelSize: Theme.fontSizeMedium
            }
            Label {
                width: parent.width
                text: page.live ? (page.room.currentSpeaker || "") : ""
                visible: text !== ""
                color: Theme.secondaryColor
                font.pixelSize: Theme.fontSizeExtraSmall
            }

            // Sprache dieser Wiedergabe wechseln
            Button {
                visible: page.live ? ((page.audioOnly ? page.room.translatedAudioUrl : page.room.translatedVideoUrl) || "") !== ""
                                   : !page.offline && (page.source !== "" || page.resolveError !== "")
                width: Theme.buttonWidthMedium
                text: page.live ? (page.translated ? qsTr("To the original") : qsTr("To the translation"))
                                : qsTr("Language: %1").arg(page.languageFellBack ? page.languageName("original")
                                                          : page.languageName(page.recordingLanguage !== "" ? page.recordingLanguage
                                                                                                            : recordingRepository.preferredLanguage))
                onClicked: {
                    page.switchLanguage()
                    hideTimer.restart()
                }
            }
        }

        // Aufzeichnung: dieselben Sprünge wie auf dem Sperrbildschirm
        Button {
            anchors { verticalCenter: parent.verticalCenter; right: playButton.left; rightMargin: Theme.paddingLarge }
            visible: !page.live && player.seekable
            width: Theme.buttonWidthSmall * 0.6
            text: "−45 s"
            onClicked: {
                page.resumePending = false   // Hand schlägt Fortsetzen
                player.seek(Math.max(0, player.position - 45000))
                hideTimer.restart()
                page.saveProgress()
            }
        }
        Button {
            anchors { verticalCenter: parent.verticalCenter; left: playButton.right; leftMargin: Theme.paddingLarge }
            visible: !page.live && player.seekable
            width: Theme.buttonWidthSmall * 0.6
            text: "+30 s"
            onClicked: {
                page.resumePending = false   // Hand schlägt Fortsetzen
                player.seek(Math.min(player.duration, player.position + 30000))
                hideTimer.restart()
                page.saveProgress()
            }
        }

        IconButton {
            id: playButton
            anchors.centerIn: parent
            icon.source: player.playbackState === MediaPlayer.PlayingState ? "image://theme/icon-l-pause"
                                                                           : "image://theme/icon-l-play"
            onClicked: {
                if (player.playbackState === MediaPlayer.PlayingState) {
                    player.pause()
                } else if (page.live) {
                    // Live: nach einer Pause wieder an der aktuellen Stelle einsteigen.
                    player.stop()
                    player.play()
                } else {
                    player.play()
                }
                hideTimer.restart()
            }
        }

        // Aufzeichnung: Position und Spulen
        Item {
            anchors { left: parent.left; right: parent.right; bottom: parent.bottom; bottomMargin: Theme.paddingLarge }
            height: seek.height
            visible: !page.live && player.duration > 0

            Rectangle {
                anchors.fill: parent
                anchors.topMargin: -Theme.paddingLarge
                anchors.bottomMargin: -Theme.paddingLarge
                gradient: Gradient {
                    GradientStop { position: 0; color: "transparent" }
                    GradientStop { position: 1; color: Theme.rgba("black", 0.8) }
                }
            }

            Slider {
                id: seek
                width: parent.width
                minimumValue: 0
                maximumValue: Math.max(1, player.duration)
                value: 0
                valueText: page.formatTime(value) + " / " + page.formatTime(player.duration)
                // Silica-Slider: "down" statt pressed/released
                onDownChanged: {
                    if (!down) {
                        page.resumePending = false
                        player.seek(value)
                        page.saveProgress()
                    }
                    hideTimer.restart()
                }

                Binding {
                    target: seek
                    property: "value"
                    value: player.position
                    when: !seek.down
                }
            }
        }

        Label {
            anchors { bottom: parent.bottom; bottomMargin: Theme.paddingLarge; horizontalCenter: parent.horizontalCenter }
            width: parent.width - 2 * Theme.horizontalPageMargin
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            visible: player.error !== MediaPlayer.NoError || page.resolveError !== ""
            text: page.resolveError !== "" ? page.resolveError
                                           : qsTr("Playback not possible: %1").arg(player.errorString)
            color: Theme.errorColor
            font.pixelSize: Theme.fontSizeSmall
        }

        Button {
            anchors { bottom: parent.bottom; bottomMargin: 3 * Theme.paddingLarge + Theme.itemSizeSmall; horizontalCenter: parent.horizontalCenter }
            property string link: page.live ? (page.room.link || "") : page.fallbackLink
            visible: (player.error !== MediaPlayer.NoError || page.resolveError !== "") && link !== ""
            text: qsTr("Open in browser")
            onClicked: Qt.openUrlExternally(link)
        }
    }

    // Cover: zeigt, was läuft, und schaltet Abspielen/Pause
    Binding { target: nowPlaying; property: "title"; value: mprisLoader.item ? mprisLoader.item.title : page.recordingTitle }
    Binding {
        target: nowPlaying; property: "subtitle"
        value: page.live ? qsTr("Live · %1").arg(page.room.name || page.roomSlug)
                         : (player.duration > 0 ? page.formatTime(player.position) + " / " + page.formatTime(player.duration) : "")
    }
    Binding { target: nowPlaying; property: "playing"; value: player.playbackState === MediaPlayer.PlayingState }
    Binding { target: nowPlaying; property: "live"; value: page.live }
    Connections {
        target: nowPlaying
        onTogglePlayRequested: {
            if (player.playbackState === MediaPlayer.PlayingState) {
                player.pause()
            } else {
                if (page.live)
                    player.stop()   // live wieder an der aktuellen Stelle einsteigen
                player.play()
            }
        }
    }

    Component.onDestruction: {
        nowPlaying.release(page)
        saveProgress()
        played = false   // stop() setzt die Position auf 0, das darf nicht mehr gespeichert werden
        player.stop()
    }
}
