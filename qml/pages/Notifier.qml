// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.0
import Sailfish.Silica 1.0
import Nemo.Notifications 1.0
import Nemo.KeepAlive 1.2
import "Playback.js" as Playback

// Meldungen und Hintergrund-Wecker. Wird in harbour-chaosfish.qml per Loader geladen:
// Fehlt ein Nemo-Modul oder stimmt ein Name nicht, fallen nur die Meldungen aus, nicht die App.
Item {
    id: notifier

    // Fenster, das beim Antippen nach vorn geholt wird (ApplicationWindow)
    property var window

    // Eine Meldung pro Session und Art: Die Startmeldung ersetzt die Vorwarnung (ADR-006),
    // Änderungen stehen daneben.
    property var notifications: ({})

    function show(kind, guid, summary, body, openLive, roomGuid, targetGuid) {
        var key = (kind === "change" ? "c:" : (kind === "download" ? "d:" : "r:")) + guid
        var n = notifications[key]
        if (!n) {
            n = notificationComponent.createObject(notifier)
            notifications[key] = n
        }
        n.guid = guid
        n.openLive = openLive
        n.roomGuid = roomGuid
        n.targetGuid = targetGuid || ""
        n.summary = summary
        n.body = body
        n.previewSummary = summary
        n.previewBody = body
        n.publish()
    }

    function open(n) {
        if (window)
            window.activate()
        if (n.openLive && Playback.liveRow(n.roomGuid) >= 0)
            Playback.playLive(n.roomGuid)
        else
            Playback.openSession(n.targetGuid !== "" ? n.targetGuid : n.guid)   // moved event: neue Session
    }

    Connections {
        target: reminderService
        onNotify: notifier.show(kind, guid, summary, body, openLive, roomGuid, targetGuid)
    }

    // Downloads (ADR-013): Meldung, wenn eine Datei fertig ist oder scheitert
    Connections {
        target: downloadService
        onFinished: notifier.show("download", guid, qsTr("Download finished"), title, false, "", "")
        onFailed: notifier.show("download", guid, qsTr("Download failed"), title + " · " + error, false, "", "")
    }

    // Gerät wach halten, solange heruntergeladen wird; sonst hält der Ruhezustand den Download an.
    KeepAlive {
        enabled: downloadService.active
    }

    Component {
        id: notificationComponent
        Notification {
            property string guid
            property bool openLive
            property string roomGuid
            property string targetGuid

            appName: "Chaosfish"
            appIcon: "harbour-chaosfish"
            // Ohne "default"-Aktion reagiert die Meldung nicht aufs Antippen. Den D-Bus-Aufruf
            // bedient niemand; die App erfährt das Antippen über clicked(), solange sie läuft.
            remoteActions: [{
                "name": "default",
                "displayName": qsTr("Open"),
                "service": "io.github.sico93.harbourchaosfish",
                "path": "/",
                "iface": "io.github.sico93.harbourchaosfish",
                "method": "open",
                "arguments": [guid]
            }]
            onClicked: notifier.open(this)
        }
    }

    // Weckt das Gerät im Ruhezustand: öfter, wenn bald eine Meldung ansteht.
    // Ohne finished() bliebe das Gerät wach; 20 s reichen für einen Fahrplan-Abruf.
    BackgroundJob {
        id: job
        enabled: bookmarkStore.count > 0 && (reminderService.remindersEnabled || reminderService.changesEnabled)
        frequency: reminderService.dueSoon ? BackgroundJob.TwoAndHalfMinutes : BackgroundJob.FifteenMinutes
        onTriggered: {
            reminderService.wake()
            finishTimer.restart()
        }
    }

    Timer {
        id: finishTimer
        interval: 20 * 1000
        onTriggered: job.finished()
    }
}
