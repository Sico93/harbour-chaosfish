// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.0
import Sailfish.Silica 1.0

Page {
    id: page
    allowedOrientations: Orientation.All

    function timeText(seconds) {
        if (!seconds)
            return qsTr("never")
        return Qt.formatDateTime(new Date(seconds * 1000), "d.M. hh:mm")
    }

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        Column {
            id: column
            width: parent.width
            spacing: Theme.paddingMedium

            PageHeader { title: qsTr("About Chaosfish") }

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
                text: qsTr("Schedule, watchlist and livestreams of the Chaos Communication Congress for Sailfish OS.")
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.secondaryHighlightColor
            }

            SectionHeader { text: qsTr("Project") }

            DetailItem { label: qsTr("Version"); value: appVersion }
            DetailItem { label: qsTr("License"); value: "GPLv3" }
            DetailItem { label: qsTr("Development"); value: qsTr("mostly with AI assistance (Claude Code)") }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Source code on GitHub")
                onClicked: Qt.openUrlExternally("https://github.com/Sico93/harbour-chaosfish")
            }

            SectionHeader { text: qsTr("Data") }

            DetailItem { label: qsTr("Event"); value: scheduleModel.conferenceTitle || "–" }
            DetailItem { label: qsTr("Sessions in the schedule"); value: scheduleModel.totalCount }
            DetailItem { label: qsTr("Schedule"); value: scheduleRepository.statusText || "–" }
            DetailItem { label: qsTr("Recordings"); value: recordingRepository.count }
            DetailItem { label: qsTr("On watchlist"); value: bookmarkStore.count }
            DetailItem { label: qsTr("Livestream rooms"); value: livestreamRepository.roomCount }
            DetailItem { label: qsTr("Livestreams fetched"); value: page.timeText(livestreamRepository.lastUpdate) }
            DetailItem {
                label: qsTr("Last error")
                value: livestreamRepository.lastError
                visible: livestreamRepository.lastError !== ""
            }

            SectionHeader { text: qsTr("Sources") }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.secondaryColor
                text: qsTr("Schedule: fahrplan.events.ccc.de · Recordings: media.ccc.de · Livestreams: streaming.media.ccc.de (C3VOC). Chaosfish is not an official CCC project.")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                wrapMode: Text.Wrap
                textFormat: Text.StyledText
                linkColor: Theme.highlightColor
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.secondaryColor
                text: qsTr("App icon: based on <a href=\"https://blinry.org/voctocat/\">“Voctocat”</a> by blinry, modified, <a href=\"https://creativecommons.org/licenses/by-sa/4.0/\">CC BY-SA 4.0</a>. Not endorsed by blinry, C3VOC or CCC.")
                onLinkActivated: Qt.openUrlExternally(link)
            }

            SectionHeader { text: qsTr("Technical") }

            DetailItem { label: "Qt"; value: qtVersion }
            DetailItem { label: qsTr("Data"); value: dataDir }
        }

        VerticalScrollDecorator { }
    }
}
