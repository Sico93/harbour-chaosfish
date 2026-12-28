// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.0
import Sailfish.Silica 1.0
import "RecordingText.js" as RecordingText

Page {
    id: page
    allowedOrientations: Orientation.All

    property string guid
    property string sessionTitle
    property string subtitle
    property string room
    property string day
    property string startTime
    property string endTime
    property string persons
    property string track
    property string trackColor
    property string languages
    property string type
    property string sessionState
    property string recordingStatus
    property string mediaUrl
    property string url

    property bool marked: bookmarkStore.isMarked(guid)

    Connections {
        target: bookmarkStore
        onMarkedChanged: {
            if (guid === page.guid)
                page.marked = marked
        }
    }

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        PullDownMenu {
            MenuItem {
                visible: page.url !== ""
                text: qsTr("Im Fahrplan öffnen")
                onClicked: Qt.openUrlExternally(page.url)
            }
            MenuItem {
                visible: page.mediaUrl !== ""
                text: qsTr("Auf media.ccc.de ansehen")
                onClicked: Qt.openUrlExternally(page.mediaUrl)
            }
            MenuItem {
                text: page.marked ? qsTr("Markierung entfernen") : qsTr("Markieren")
                onClicked: bookmarkStore.toggle(page.guid)
            }
        }

        Column {
            id: column
            width: parent.width

            PageHeader {
                title: page.sessionTitle
                description: page.subtitle
            }

            Item {
                width: parent.width
                height: Math.max(markButton.height, trackRow.height)

                Row {
                    id: trackRow
                    x: Theme.horizontalPageMargin
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: Theme.paddingMedium
                    visible: page.track !== ""

                    Rectangle {
                        width: Theme.paddingMedium
                        height: Theme.paddingMedium
                        radius: width / 2
                        anchors.verticalCenter: parent.verticalCenter
                        color: page.trackColor !== "" ? page.trackColor : "transparent"
                    }
                    Label {
                        text: page.track
                        color: Theme.highlightColor
                        font.pixelSize: Theme.fontSizeSmall
                    }
                }

                IconButton {
                    id: markButton
                    anchors {
                        right: parent.right
                        rightMargin: Theme.horizontalPageMargin
                        verticalCenter: parent.verticalCenter
                    }
                    icon.source: page.marked ? "image://theme/icon-m-favorite-selected" : "image://theme/icon-m-favorite"
                    onClicked: bookmarkStore.toggle(page.guid)
                }
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                visible: page.sessionState === "CANCELED"
                text: qsTr("Fällt aus")
                color: Theme.errorColor
            }

            DetailItem { label: qsTr("Zeit"); value: page.day + ", " + page.startTime + "–" + page.endTime }
            DetailItem { label: qsTr("Raum"); value: page.room || qsTr("kein Raum angegeben") }
            DetailItem { label: qsTr("Aufzeichnung"); value: RecordingText.label(page.recordingStatus, page.mediaUrl) }
            DetailItem { label: qsTr("Personen"); value: page.persons; visible: page.persons !== "" }
            DetailItem { label: qsTr("Sprache"); value: page.languages; visible: page.languages !== "" }
            DetailItem { label: qsTr("Art"); value: page.type; visible: page.type !== "" }

            Item { width: 1; height: Theme.paddingLarge }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: page.mediaUrl !== ""
                text: qsTr("Auf media.ccc.de ansehen")
                onClicked: Qt.openUrlExternally(page.mediaUrl)
            }
        }

        VerticalScrollDecorator { }
    }
}
