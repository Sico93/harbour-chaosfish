// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.0
import Sailfish.Silica 1.0

// Cover: Was spielt gerade? Sonst laufende und nächste markierte Sessions, sonst die Veranstaltung.
CoverBackground {
    id: cover

    property bool playing: nowPlaying.active
    // Neu berechnen, wenn die Uhr tickt oder sich die Watchlist ändert
    property var items: {
        var dependsOn = [clock.now, watchlistModel.count, bookmarkStore.count, scheduleModel.totalCount]
        return watchlistModel.coverItems(clock.now, 3)
    }

    // 1) Player
    Column {
        visible: cover.playing
        anchors { left: parent.left; right: parent.right; top: parent.top; margins: Theme.paddingLarge }
        spacing: Theme.paddingSmall

        Label {
            text: nowPlaying.live ? qsTr("● Live") : qsTr("Aufzeichnung")
            color: Theme.highlightColor
            font.pixelSize: Theme.fontSizeExtraSmall
        }
        Label {
            width: parent.width
            text: nowPlaying.title
            wrapMode: Text.Wrap
            maximumLineCount: 5
            elide: Text.ElideRight
            font.pixelSize: Theme.fontSizeSmall
        }
        Label {
            width: parent.width
            text: nowPlaying.subtitle
            truncationMode: TruncationMode.Fade
            color: Theme.secondaryColor
            font.pixelSize: Theme.fontSizeExtraSmall
        }
    }

    // 2) Watchlist: läuft jetzt und demnächst
    Column {
        visible: !cover.playing && cover.items.length > 0
        anchors { left: parent.left; right: parent.right; top: parent.top; margins: Theme.paddingLarge }
        spacing: Theme.paddingMedium

        Repeater {
            model: cover.items
            Column {
                width: parent.width
                Label {
                    text: modelData.running ? qsTr("● Läuft") : modelData.startTime
                    color: Theme.highlightColor
                    font.pixelSize: Theme.fontSizeExtraSmall
                    font.bold: modelData.running
                }
                Label {
                    width: parent.width
                    text: modelData.title
                    wrapMode: Text.Wrap
                    maximumLineCount: 2
                    elide: Text.ElideRight
                    font.pixelSize: Theme.fontSizeExtraSmall
                }
                Label {
                    width: parent.width
                    text: modelData.room
                    truncationMode: TruncationMode.Fade
                    color: Theme.secondaryColor
                    font.pixelSize: Theme.fontSizeTiny
                }
            }
        }
    }

    // 3) Nichts markiert oder vorbei
    Column {
        visible: !cover.playing && cover.items.length === 0
        anchors.centerIn: parent
        width: parent.width - 2 * Theme.paddingLarge
        spacing: Theme.paddingMedium

        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: scheduleModel.conferenceTitle || "Chaosfish"
            wrapMode: Text.Wrap
            font.pixelSize: Theme.fontSizeMedium
        }
        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("%n Einträge", "", scheduleModel.count)
            font.pixelSize: Theme.fontSizeSmall
            color: Theme.secondaryColor
        }
    }

    CoverActionList {
        enabled: cover.playing
        CoverAction {
            iconSource: nowPlaying.playing ? "image://theme/icon-cover-pause" : "image://theme/icon-cover-play"
            onTriggered: nowPlaying.requestTogglePlay()
        }
    }
    CoverActionList {
        enabled: !cover.playing
        CoverAction {
            iconSource: "image://theme/icon-cover-refresh"
            onTriggered: scheduleRepository.refresh()
        }
    }
}
