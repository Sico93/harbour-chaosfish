// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.0
import Sailfish.Silica 1.0

Page {
    id: page
    allowedOrientations: Orientation.All

    function timeText(seconds) {
        if (!seconds)
            return qsTr("noch nie")
        return Qt.formatDateTime(new Date(seconds * 1000), "d.M. hh:mm")
    }

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        Column {
            id: column
            width: parent.width
            spacing: Theme.paddingMedium

            PageHeader { title: qsTr("Über Chaosfish") }

            Image {
                anchors.horizontalCenter: parent.horizontalCenter
                source: "/usr/share/icons/hicolor/172x172/apps/harbour-chaosfish.png"
                width: Theme.itemSizeHuge
                height: width
                sourceSize { width: width; height: height }
            }

            Label {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "Chaosfish " + appVersion
                font.pixelSize: Theme.fontSizeLarge
                color: Theme.highlightColor
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                text: qsTr("Fahrplan, Watchlist und Livestreams des Chaos Communication Congress für Sailfish OS.")
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.secondaryHighlightColor
            }

            SectionHeader { text: qsTr("Projekt") }

            DetailItem { label: qsTr("Version"); value: appVersion }
            DetailItem { label: qsTr("Lizenz"); value: "GPLv3" }
            DetailItem { label: qsTr("Entwicklung"); value: qsTr("überwiegend mit KI-Unterstützung (Claude Code)") }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Quelltext auf GitHub")
                onClicked: Qt.openUrlExternally("https://github.com/Sico93/harbour-chaosfish")
            }

            SectionHeader { text: qsTr("Daten") }

            DetailItem { label: qsTr("Veranstaltung"); value: scheduleModel.conferenceTitle || "–" }
            DetailItem { label: qsTr("Sessions im Fahrplan"); value: scheduleModel.totalCount }
            DetailItem { label: qsTr("Fahrplan"); value: scheduleRepository.statusText || "–" }
            DetailItem { label: qsTr("Aufzeichnungen"); value: recordingRepository.count }
            DetailItem { label: qsTr("Markiert"); value: bookmarkStore.count }
            DetailItem { label: qsTr("Livestream-Räume"); value: livestreamRepository.roomCount }
            DetailItem { label: qsTr("Livestreams abgerufen"); value: page.timeText(livestreamRepository.lastUpdate) }
            DetailItem {
                label: qsTr("Letzter Fehler")
                value: livestreamRepository.lastError
                visible: livestreamRepository.lastError !== ""
            }

            SectionHeader { text: qsTr("Quellen") }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.secondaryColor
                text: qsTr("Fahrplan: fahrplan.events.ccc.de · Aufzeichnungen: media.ccc.de · Livestreams: streaming.media.ccc.de (C3VOC). Chaosfish ist kein offizielles Projekt des CCC.")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                wrapMode: Text.Wrap
                textFormat: Text.StyledText
                linkColor: Theme.highlightColor
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.secondaryColor
                text: qsTr("App-Symbol: basiert auf <a href=\"https://blinry.org/voctocat/\">„Voctocat“</a> von blinry, verändert, <a href=\"https://creativecommons.org/licenses/by-sa/4.0/\">CC BY-SA 4.0</a>. Keine Unterstützung durch blinry, C3VOC oder CCC.")
                onLinkActivated: Qt.openUrlExternally(link)
            }

            SectionHeader { text: qsTr("Technik") }

            DetailItem { label: "Qt"; value: qtVersion }
            DetailItem { label: qsTr("Daten"); value: dataDir }
        }

        VerticalScrollDecorator { }
    }
}
