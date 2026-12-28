// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.0
import Sailfish.Silica 1.0
import QtMultimedia 5.0
import Nemo.KeepAlive 1.2

// Einfacher Player für Livestreams (HLS). Antippen blendet die Bedienung ein und aus.
// Der Titel kommt laufend aus dem Livestream-Model, damit er beim Wechsel der Session stimmt.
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

    property var room: ({})

    function updateRoom() {
        room = livestreamModel.get(livestreamModel.rowForRoom(roomSlug))
    }

    Component.onCompleted: updateRoom()

    Connections {
        target: livestreamModel
        onDataChanged: page.updateRoom()
        onModelReset: page.updateRoom()
    }

    // Titel aktuell halten, auch während der Wiedergabe (siehe harbour-chaosfish.qml).
    property bool wantsLivestreams: true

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
    }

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
        running: player.playbackState === MediaPlayer.PlayingState && controls.visible
        onTriggered: controls.visible = false
    }

    BusyIndicator {
        anchors.centerIn: parent
        size: BusyIndicatorSize.Large
        running: player.status === MediaPlayer.Loading || player.status === MediaPlayer.Stalled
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
                text: (page.room.name || page.roomSlug) + (page.translated ? " · " + qsTr("Übersetzung") : "")
                          + (page.audioOnly ? " · " + qsTr("nur Ton") : "")
                color: Theme.highlightColor
                font.pixelSize: Theme.fontSizeSmall
            }
            Label {
                width: parent.width
                text: page.room.currentGuid ? page.room.currentTitle : ""
                visible: text !== ""
                color: "white"
                wrapMode: Text.Wrap
                maximumLineCount: 2
                elide: Text.ElideRight
                font.pixelSize: Theme.fontSizeMedium
            }
            Label {
                width: parent.width
                text: page.room.currentSpeaker || ""
                visible: text !== ""
                color: Theme.secondaryColor
                font.pixelSize: Theme.fontSizeExtraSmall
            }
        }

        IconButton {
            anchors.centerIn: parent
            icon.source: player.playbackState === MediaPlayer.PlayingState ? "image://theme/icon-l-pause"
                                                                           : "image://theme/icon-l-play"
            onClicked: {
                if (player.playbackState === MediaPlayer.PlayingState) {
                    player.pause()
                } else {
                    // Live: nach einer Pause wieder an der aktuellen Stelle einsteigen.
                    player.stop()
                    player.play()
                }
                hideTimer.restart()
            }
        }

        Label {
            anchors { bottom: parent.bottom; bottomMargin: Theme.paddingLarge; horizontalCenter: parent.horizontalCenter }
            width: parent.width - 2 * Theme.horizontalPageMargin
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            visible: player.error !== MediaPlayer.NoError
            text: qsTr("Wiedergabe nicht möglich: %1").arg(player.errorString)
            color: Theme.errorColor
            font.pixelSize: Theme.fontSizeSmall
        }

        Button {
            anchors { bottom: parent.bottom; bottomMargin: 3 * Theme.paddingLarge + Theme.itemSizeSmall; horizontalCenter: parent.horizontalCenter }
            visible: player.error !== MediaPlayer.NoError && (page.room.link || "") !== ""
            text: qsTr("Im Browser öffnen")
            onClicked: Qt.openUrlExternally(page.room.link)
        }
    }

    Component.onDestruction: player.stop()
}
