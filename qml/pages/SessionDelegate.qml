// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.0
import Sailfish.Silica 1.0
import "RecordingText.js" as RecordingText

// Eine Zeile im Fahrplan bzw. in der Watchlist.
// Links ein Farbbalken für den Track, dann Zeit, Titel und eine Zeile mit Raum, Track und Aufzeichnung.
ListItem {
    id: item
    contentHeight: Math.max(Theme.itemSizeMedium, content.height + 2 * Theme.paddingSmall)

    function openDetails() {
        pageStack.push(Qt.resolvedUrl("SessionPage.qml"), {
            guid: model.guid,
            sessionTitle: model.title,
            subtitle: model.subtitle,
            room: model.room,
            day: model.day,
            startTime: model.startTime,
            endTime: model.endTime,
            persons: model.persons,
            track: model.track,
            trackColor: model.trackColor,
            languages: model.languages,
            type: model.type,
            sessionState: model.state,
            recordingStatus: model.recordingStatus,
            mediaUrl: model.mediaUrl,
            url: model.url
        })
    }

    onClicked: openDetails()

    menu: Component {
        ContextMenu {
            MenuItem {
                text: model.marked ? qsTr("Markierung entfernen") : qsTr("Markieren")
                onClicked: bookmarkStore.toggle(model.guid)
            }
            MenuItem {
                visible: model.mediaUrl !== ""
                text: qsTr("Auf media.ccc.de ansehen")
                onClicked: Qt.openUrlExternally(model.mediaUrl)
            }
        }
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
            color: item.highlighted ? Theme.highlightColor : Theme.primaryColor
        }
        Label {
            text: model.endTime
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
            font.strikeout: model.state === "CANCELED"
            color: item.highlighted ? Theme.highlightColor : Theme.primaryColor
            wrapMode: Text.Wrap
            maximumLineCount: 2
            elide: Text.ElideRight
        }
        Label {
            width: parent.width
            text: [model.room, model.track, RecordingText.shortLabel(model.recordingStatus, model.mediaUrl)]
                  .filter(function (s) { return s !== "" }).join(" · ")
            font.pixelSize: Theme.fontSizeExtraSmall
            color: item.highlighted ? Theme.secondaryHighlightColor : Theme.secondaryColor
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
