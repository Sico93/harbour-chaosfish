// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.0
import Sailfish.Silica 1.0
import "RecordingText.js" as RecordingText

Page {
    id: page
    allowedOrientations: Orientation.All

    property string sessionTitle
    property string subtitle
    property string room
    property string day
    property string startTime
    property string endTime
    property string persons
    property string track
    property string languages
    property string type
    property string sessionState
    property string recordingStatus
    property string url

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        PullDownMenu {
            enabled: page.url !== ""
            MenuItem {
                text: qsTr("Im Browser öffnen")
                onClicked: Qt.openUrlExternally(page.url)
            }
        }

        Column {
            id: column
            width: parent.width

            PageHeader {
                title: page.sessionTitle
                description: page.subtitle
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
            DetailItem { label: qsTr("Aufzeichnung"); value: RecordingText.label(page.recordingStatus) }
            DetailItem { label: qsTr("Personen"); value: page.persons; visible: page.persons !== "" }
            DetailItem { label: qsTr("Track"); value: page.track; visible: page.track !== "" }
            DetailItem { label: qsTr("Sprache"); value: page.languages; visible: page.languages !== "" }
            DetailItem { label: qsTr("Art"); value: page.type; visible: page.type !== "" }
        }

        VerticalScrollDecorator { }
    }
}
