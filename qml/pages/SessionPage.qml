// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.0
import Sailfish.Silica 1.0
import Sailfish.Share 1.0
import "RecordingText.js" as RecordingText
import "Playback.js" as Playback

// Details einer Session. Bekommt nur die guid und liest den Rest aus dem Fahrplan,
// damit Liste, Matrix und Livestream-Seite sie gleich öffnen und neue Daten ankommen.
Page {
    id: page
    allowedOrientations: Orientation.All

    property string guid
    property var s: ({})

    function reload() {
        var d = scheduleModel.sessionDetails(guid)
        // Nicht mehr im Fahrplan: Nur die Watchlist kennt den letzten Stand.
        if (d.guid === undefined)
            d = watchlistModel.sessionDetails(guid)
        s = d
    }

    Component.onCompleted: reload()

    // Markieren meldet das Model nur für sichtbare Zeilen; hier also direkt am Speicher horchen.
    Connections {
        target: bookmarkStore
        onMarkedChanged: page.reload()
    }

    Connections {
        target: scheduleModel
        onScheduleChanged: page.reload()
        onDataChanged: page.reload()   // Markierung, neue Aufzeichnung
        onModelReset: page.reload()
    }

    Connections {
        target: bookmarkStore
        onProgressChanged: if (guid === page.guid) page.reload()
    }

    property bool running: clock.now >= (s.startUtc || 0) && clock.now < (s.endUtc || 0)
    property bool live: running && livestreamRepository.generation >= 0 && Playback.liveRow(s.roomGuid || "") >= 0
    property string mediaUrl: s.mediaUrl || ""
    // Geteilt wird die Aufzeichnung, sobald es sie gibt, sonst der Eintrag im Fahrplan.
    property string shareUrl: mediaUrl !== "" ? mediaUrl : (s.url || "")

    // Links als „text/x-url“ wie der Browser; „data“ zusätzlich für Ziele,
    // die nur die dokumentierten Schlüssel lesen (Forum: E-Mail zeigt den Link im Text).
    ShareAction {
        id: shareAction
        mimeType: "text/x-url"
        title: qsTr("Link teilen")
    }

    function shareLink() {
        shareAction.resources = [{
            "type": "text/x-url",
            "data": page.shareUrl,
            "status": page.shareUrl,
            "linkTitle": page.s.title || page.shareUrl
        }]
        shareAction.trigger()
    }

    function copyLink() {
        Clipboard.text = page.shareUrl
        if (typeof Notices !== "undefined")
            Notices.show(qsTr("Link kopiert"), Notice.Short)
    }

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        PullDownMenu {
            MenuItem {
                visible: page.shareUrl !== ""
                text: qsTr("Link kopieren")
                onClicked: page.copyLink()
            }
            MenuItem {
                visible: page.shareUrl !== ""
                text: qsTr("Teilen")
                onClicked: page.shareLink()
            }
            MenuItem {
                visible: (page.s.url || "") !== ""
                text: qsTr("Im Fahrplan öffnen")
                onClicked: Qt.openUrlExternally(page.s.url)
            }
            MenuItem {
                visible: page.mediaUrl !== ""
                text: qsTr("Auf media.ccc.de öffnen")
                onClicked: Qt.openUrlExternally(page.mediaUrl)
            }
            MenuItem {
                visible: page.s.progress > 0
                text: qsTr("Abspielstatus zurücksetzen")
                onClicked: bookmarkStore.resetProgress(page.guid)
            }
            MenuItem {
                visible: page.mediaUrl !== ""
                text: page.s.watched ? qsTr("Als nicht gesehen markieren") : qsTr("Als gesehen markieren")
                onClicked: bookmarkStore.setWatched(page.guid, !page.s.watched)
            }
            MenuItem {
                text: qsTr("Auf Listen …")
                onClicked: Playback.chooseLists(page.guid)
            }
        }

        Column {
            id: column
            width: parent.width

            // Wie PageHeader, aber lange Titel brechen um statt abgeschnitten zu werden
            Column {
                width: parent.width
                spacing: Theme.paddingSmall

                Item { width: 1; height: Theme.paddingLarge + Theme.paddingSmall }

                Label {
                    x: Theme.horizontalPageMargin
                    width: parent.width - 2 * Theme.horizontalPageMargin
                    text: page.s.title || ""
                    wrapMode: Text.Wrap
                    horizontalAlignment: Text.AlignRight
                    color: Theme.highlightColor
                    font.pixelSize: Theme.fontSizeLarge
                    font.family: Theme.fontFamilyHeading
                }
                Label {
                    x: Theme.horizontalPageMargin
                    width: parent.width - 2 * Theme.horizontalPageMargin
                    visible: text !== ""
                    text: page.s.subtitle || ""
                    wrapMode: Text.Wrap
                    horizontalAlignment: Text.AlignRight
                    color: Theme.secondaryHighlightColor
                    font.pixelSize: Theme.fontSizeSmall
                }

                Item { width: 1; height: Theme.paddingMedium }
            }

            Item {
                width: parent.width
                height: Math.max(markButton.height, trackRow.height)

                Row {
                    id: trackRow
                    x: Theme.horizontalPageMargin
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: Theme.paddingMedium
                    visible: (page.s.track || "") !== ""

                    Rectangle {
                        width: Theme.paddingMedium
                        height: Theme.paddingMedium
                        radius: width / 2
                        anchors.verticalCenter: parent.verticalCenter
                        color: page.s.trackColor ? page.s.trackColor : "transparent"
                    }
                    Label {
                        text: page.s.track || ""
                        color: Theme.highlightColor
                        font.pixelSize: Theme.fontSizeSmall
                    }
                }

                IconButton {
                    id: shareButton
                    visible: page.shareUrl !== ""
                    anchors {
                        right: markButton.left
                        verticalCenter: parent.verticalCenter
                    }
                    icon.source: "image://theme/icon-m-share"
                    onClicked: page.shareLink()
                }

                IconButton {
                    id: markButton
                    anchors {
                        right: parent.right
                        rightMargin: Theme.horizontalPageMargin
                        verticalCenter: parent.verticalCenter
                    }
                    icon.source: page.s.marked ? "image://theme/icon-m-favorite-selected" : "image://theme/icon-m-favorite"
                    // Tipp: Standardliste; lange drücken: Auswahl der Listen (ADR-015)
                    onClicked: Playback.tapStar(page.guid)
                    onPressAndHold: Playback.chooseLists(page.guid)
                }
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                visible: page.s.state === "CANCELED" || page.s.state === "REMOVED"
                text: page.s.state === "REMOVED" ? qsTr("Nicht mehr im Fahrplan") : qsTr("Fällt aus")
                color: Theme.errorColor
            }

            // „(moved event)“: Die Session wurde neu angelegt (ADR-008)
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: (page.s.movedToGuid || "") !== ""
                text: qsTr("Neu angelegt: zur neuen Session")
                onClicked: Playback.openSession(page.s.movedToGuid)
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                visible: page.running
                text: qsTr("● Läuft gerade")
                color: Theme.highlightColor
                font.bold: true
            }

            DetailItem { label: qsTr("Zeit"); value: (page.s.day || "") + ", " + (page.s.startTime || "") + "–" + (page.s.endTime || "") }
            DetailItem { label: qsTr("Raum"); value: page.s.room || qsTr("kein Raum angegeben") }
            DetailItem { label: qsTr("Aufzeichnung"); value: RecordingText.label(page.s.recordingStatus, page.mediaUrl, page.s.state) }
            DetailItem {
                label: qsTr("Fortschritt")
                visible: page.s.progress > 0
                value: page.s.watched ? qsTr("gesehen")
                                      : qsTr("%1 % · noch %n min", "", page.s.remainingMinutes).arg(Math.round(page.s.progress * 100))
            }
            DetailItem { label: qsTr("Personen"); value: page.s.persons || ""; visible: (page.s.persons || "") !== "" }
            DetailItem { label: qsTr("Sprache"); value: page.s.languages || ""; visible: (page.s.languages || "") !== "" }
            DetailItem { label: qsTr("Art"); value: page.s.type || ""; visible: (page.s.type || "") !== "" }

            Item { width: 1; height: Theme.paddingLarge }

            Column {
                width: parent.width
                spacing: Theme.paddingMedium

                Button {
                    anchors.horizontalCenter: parent.horizontalCenter
                    visible: page.live
                    text: qsTr("Livestream ansehen")
                    onClicked: Playback.playLive(page.s.roomGuid)
                }
                Button {
                    anchors.horizontalCenter: parent.horizontalCenter
                    visible: page.mediaUrl !== ""
                    text: page.s.resumeMs > 0 ? qsTr("Weiterschauen") : qsTr("Aufzeichnung abspielen")
                    onClicked: Playback.playRecording(page.guid, page.s.title, page.mediaUrl)
                }
            }

            // Kurzfassung und Beschreibung aus dem Fahrplan, Markdown als StyledText (src/core/richtext)
            SectionHeader {
                text: qsTr("Beschreibung")
                visible: (page.s.abstractText || "") !== "" || (page.s.descriptionText || "") !== ""
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                visible: text !== ""
                text: page.s.abstractText || ""
                textFormat: Text.StyledText
                wrapMode: Text.Wrap
                color: Theme.highlightColor
                linkColor: Theme.primaryColor
                font.pixelSize: Theme.fontSizeSmall
                onLinkActivated: Qt.openUrlExternally(link)
            }

            Item { width: 1; height: Theme.paddingMedium; visible: (page.s.abstractText || "") !== "" }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                visible: text !== ""
                text: page.s.descriptionText || ""
                textFormat: Text.StyledText
                wrapMode: Text.Wrap
                color: Theme.secondaryHighlightColor
                linkColor: Theme.highlightColor
                font.pixelSize: Theme.fontSizeSmall
                onLinkActivated: Qt.openUrlExternally(link)
            }

            Item { width: 1; height: Theme.paddingLarge }
        }

        VerticalScrollDecorator { }
    }
}
