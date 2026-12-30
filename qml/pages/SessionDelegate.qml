// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.0
import Sailfish.Silica 1.0
import "RecordingText.js" as RecordingText
import "Playback.js" as Playback

// Eine Zeile im Fahrplan bzw. in der Watchlist.
// Links ein Farbbalken für den Track, dann Zeit, Titel und eine Zeile mit Raum, Track und Aufzeichnung.
// Laufende Sessions sind hinterlegt und tragen „● Läuft“.
ListItem {
    id: item
    contentHeight: Math.max(Theme.itemSizeMedium, content.height + 2 * Theme.paddingSmall)

    property bool running: clock.now >= model.startUtc && clock.now < model.endUtc
    // Watchlist: Bereiche statt Tage, deshalb den Wochentag unter der Uhrzeit zeigen
    property bool showDay: false
    // Seite „Aufzeichnungen“: Klickzahl statt Aufzeichnungsstatus zeigen
    property bool showViews: false
    // Ansicht einer einzelnen Liste (ADR-015): Menü nimmt die Session von dieser Liste
    property string listId: ""
    // generation als Abhängigkeit: neu prüfen, sobald neue Livestream-Daten da sind
    property bool live: running && livestreamRepository.generation >= 0 && Playback.liveRow(model.roomGuid) >= 0

    onClicked: Playback.openSession(model.guid)

    // Was die Liste neu aufbaut, läuft per onDelayedClick erst nach dem Zuklappen des Menüs,
    // sonst verschwindet die Zeile samt offenem Menü mitten in der Animation.
    menu: Component {
        ContextMenu {
            MenuItem {
                visible: item.live
                text: qsTr("Watch livestream")
                onClicked: Playback.playLive(model.roomGuid)
            }
            MenuItem {
                visible: model.mediaUrl !== ""
                text: model.resumeMs > 0 ? qsTr("Continue watching") : qsTr("Play recording")
                onClicked: Playback.playRecording(model.guid, model.title, model.mediaUrl)
            }
            MenuItem {
                visible: model.progress > 0
                text: qsTr("Reset playback state")
                onDelayedClick: bookmarkStore.resetProgress(model.guid)
            }
            MenuItem {
                visible: item.listId === ""
                text: model.marked ? qsTr("Remove from watchlist") : qsTr("Add to watchlist")
                onDelayedClick: Playback.tapStar(model.guid)
            }
            MenuItem {
                visible: item.listId !== ""
                text: qsTr("Remove from this list")
                onDelayedClick: bookmarkStore.setOnList(model.guid, item.listId, false)
            }
            MenuItem {
                text: qsTr("On lists …")
                onClicked: Playback.chooseLists(model.guid)
            }
            MenuItem {
                visible: model.mediaUrl !== ""
                text: qsTr("Open on media.ccc.de")
                onClicked: Qt.openUrlExternally(model.mediaUrl)
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        visible: item.running
        color: Theme.rgba(Theme.highlightBackgroundColor, 0.12)
    }

    Rectangle {
        id: trackBar
        x: Theme.horizontalPageMargin - Theme.paddingMedium
        width: Theme.paddingSmall
        height: parent.height - 2 * Theme.paddingSmall
        anchors.verticalCenter: parent.verticalCenter
        radius: width / 2
        color: model.trackColor !== "" ? model.trackColor : "transparent"
    }

    Column {
        id: timeColumn
        anchors {
            left: trackBar.right
            leftMargin: Theme.paddingMedium
            top: content.top
        }
        width: Theme.itemSizeSmall + Theme.paddingLarge

        Label {
            text: model.startTime
            font.pixelSize: Theme.fontSizeSmall
            font.bold: item.running
            color: item.running || item.highlighted ? Theme.highlightColor : Theme.primaryColor
        }
        Label {
            text: item.showDay ? model.weekday : model.endTime
            font.pixelSize: Theme.fontSizeExtraSmall
            color: item.highlighted ? Theme.secondaryHighlightColor : Theme.secondaryColor
        }
    }

    Column {
        id: content
        anchors {
            left: timeColumn.right
            right: markLabel.left
            rightMargin: Theme.paddingSmall
            verticalCenter: parent.verticalCenter
        }

        Label {
            width: parent.width
            text: model.title
            font.pixelSize: Theme.fontSizeSmall
            font.strikeout: model.state === "CANCELED" || model.state === "REMOVED"
            color: item.highlighted ? Theme.highlightColor : Theme.primaryColor
            wrapMode: Text.Wrap
            maximumLineCount: 2
            elide: Text.ElideRight
        }
        // Abspielfortschritt der Aufzeichnung (ADR-005)
        Item {
            width: parent.width
            height: progressLabel.height
            visible: model.progress > 0

            Rectangle {
                id: progressTrack
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width - progressLabel.width - Theme.paddingMedium
                height: Math.max(2, Theme.paddingSmall / 2)
                radius: height / 2
                color: Theme.rgba(Theme.primaryColor, 0.15)

                Rectangle {
                    width: parent.width * model.progress
                    height: parent.height
                    radius: parent.radius
                    color: model.watched ? Theme.secondaryHighlightColor : Theme.highlightColor
                }
            }
            Label {
                id: progressLabel
                anchors.right: parent.right
                text: model.watched ? qsTr("✓ Watched")
                                    : (model.remainingMinutes > 0 ? qsTr("%n min left", "", model.remainingMinutes) : "")
                font.pixelSize: Theme.fontSizeTiny
                color: Theme.highlightColor
            }
        }

        Label {
            width: parent.width
            text: model.state === "REMOVED" ? qsTr("No longer in the schedule") : [item.running ? (item.live ? qsTr("● Running · Livestream") : qsTr("● Running")) : "",
                   item.showViews ? qsTr("%1 views").arg(Number(model.viewCount || 0).toLocaleString(Qt.locale(), "f", 0)) : "",
                   model.room, model.track,
                   item.showViews ? "" : RecordingText.shortLabel(model.recordingStatus, model.mediaUrl)]
                  .filter(function (s) { return s !== "" }).join(" · ")
            font.pixelSize: Theme.fontSizeExtraSmall
            color: item.running ? Theme.highlightColor
                                : (item.highlighted ? Theme.secondaryHighlightColor : Theme.secondaryColor)
            truncationMode: TruncationMode.Fade
        }
    }

    Label {
        id: markLabel
        anchors {
            right: parent.right
            rightMargin: Theme.horizontalPageMargin
            verticalCenter: parent.verticalCenter
        }
        width: Theme.iconSizeSmall
        horizontalAlignment: Text.AlignRight
        text: model.marked ? "★" : ""
        color: Theme.highlightColor
        font.pixelSize: Theme.fontSizeMedium
    }
}
