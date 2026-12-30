// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.0
import Sailfish.Silica 1.0
import Sailfish.Share 1.0
import "RecordingText.js" as RecordingText
import "Playback.js" as Playback
import "Downloads.js" as Downloads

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

    // Fragt über onMediaUrlChanged auch die Größe des Downloads ab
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
    // Download dieser Session (ADR-013); revision hält die Bindung aktuell
    property var dl: downloadService.revision >= 0 ? downloadService.info(guid) : ({})
    property bool downloaded: dl.state === "done"
    property bool downloading: dl.state === "loading" || dl.state === "queued"
    // Größe vorab, in der eingestellten Qualität
    property int probedMb: 0
    property bool probedAudio: false

    function probeDownload() {
        if (mediaUrl !== "" && dl.state !== "done")
            downloadService.probe(guid)
    }
    onMediaUrlChanged: probeDownload()

    Connections {
        target: downloadService
        onProbed: if (guid === page.guid) { page.probedMb = sizeMb; page.probedAudio = audio }
        onQualityChanged: page.probeDownload()
    }

    RemorsePopup { id: remorse }

    // Geteilt wird die Aufzeichnung, sobald es sie gibt, sonst der Eintrag im Fahrplan.
    property string shareUrl: mediaUrl !== "" ? mediaUrl : (s.url || "")

    // Links als „text/x-url“ wie der Browser; „data“ zusätzlich für Ziele,
    // die nur die dokumentierten Schlüssel lesen (Forum: E-Mail zeigt den Link im Text).
    ShareAction {
        id: shareAction
        mimeType: "text/x-url"
        title: qsTr("Share link")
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
            Notices.show(qsTr("Link copied"), Notice.Short)
    }

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        PullDownMenu {
            MenuItem {
                visible: page.shareUrl !== ""
                text: qsTr("Copy link")
                onClicked: page.copyLink()
            }
            MenuItem {
                visible: page.shareUrl !== ""
                text: qsTr("Share")
                onClicked: page.shareLink()
            }
            MenuItem {
                visible: (page.s.url || "") !== ""
                text: qsTr("Open in the schedule")
                onClicked: Qt.openUrlExternally(page.s.url)
            }
            MenuItem {
                visible: page.mediaUrl !== ""
                text: qsTr("Open on media.ccc.de")
                onClicked: Qt.openUrlExternally(page.mediaUrl)
            }
            MenuItem {
                visible: page.s.progress > 0
                text: qsTr("Reset playback state")
                onClicked: bookmarkStore.resetProgress(page.guid)
            }
            MenuItem {
                visible: page.mediaUrl !== ""
                text: page.s.watched ? qsTr("Mark as not watched") : qsTr("Mark as watched")
                onClicked: bookmarkStore.setWatched(page.guid, !page.s.watched)
            }
            MenuItem {
                visible: page.downloading
                text: qsTr("Cancel download")
                onDelayedClick: downloadService.cancel(page.guid)
            }
            MenuItem {
                visible: page.downloaded
                text: qsTr("Delete download")
                onDelayedClick: remorse.execute(qsTr("Deleting download"), function() { downloadService.remove(page.guid) })
            }
            MenuItem {
                text: qsTr("On lists …")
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
                text: page.s.state === "REMOVED" ? qsTr("No longer in the schedule") : qsTr("Cancelled")
                color: Theme.errorColor
            }

            // „(moved event)“: Die Session wurde neu angelegt (ADR-008)
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: (page.s.movedToGuid || "") !== ""
                text: qsTr("Re-created: go to the new session")
                onClicked: Playback.openSession(page.s.movedToGuid)
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                visible: page.running
                text: qsTr("● Running now")
                color: Theme.highlightColor
                font.bold: true
            }

            DetailItem { label: qsTr("Time"); value: (page.s.day || "") + ", " + (page.s.startTime || "") + "–" + (page.s.endTime || "") }
            DetailItem { label: qsTr("Room"); value: page.s.room || qsTr("no room given") }
            DetailItem { label: qsTr("Recording"); value: RecordingText.label(page.s.recordingStatus, page.mediaUrl, page.s.state) }
            DetailItem {
                label: qsTr("Progress")
                visible: page.s.progress > 0
                value: page.s.watched ? qsTr("watched")
                                      : qsTr("%1 % · %n min left", "", page.s.remainingMinutes).arg(Math.round(page.s.progress * 100))
            }
            DetailItem { label: qsTr("People"); value: page.s.persons || ""; visible: (page.s.persons || "") !== "" }
            DetailItem { label: qsTr("Language"); value: page.s.languages || ""; visible: (page.s.languages || "") !== "" }
            DetailItem { label: qsTr("Type"); value: page.s.type || ""; visible: (page.s.type || "") !== "" }

            Item { width: 1; height: Theme.paddingLarge }

            Column {
                width: parent.width
                spacing: Theme.paddingMedium

                Button {
                    anchors.horizontalCenter: parent.horizontalCenter
                    visible: page.live
                    text: qsTr("Watch livestream")
                    onClicked: Playback.playLive(page.s.roomGuid)
                }
                Button {
                    anchors.horizontalCenter: parent.horizontalCenter
                    visible: page.mediaUrl !== "" || page.downloaded
                    text: page.s.resumeMs > 0 ? qsTr("Continue watching") : qsTr("Play recording")
                    onClicked: Playback.playRecording(page.guid, page.s.title, page.mediaUrl)
                }
                Button {
                    anchors.horizontalCenter: parent.horizontalCenter
                    visible: page.mediaUrl !== "" && !page.downloaded && !page.downloading
                    text: page.probedMb > 0
                          ? qsTr("Download (%1)").arg(Downloads.qualityName(page.probedAudio ? "audio" : downloadService.quality)
                                                      + ", " + Downloads.sizeText(page.probedMb))
                          : qsTr("Download")
                    onClicked: downloadService.start(page.guid, page.s.title || "")
                }
            }

            ProgressBar {
                width: parent.width
                visible: page.downloading
                minimumValue: 0
                maximumValue: 1
                value: page.dl.progress || 0
                label: Downloads.statusText(page.dl)
            }

            DetailItem {
                label: qsTr("Download")
                visible: page.downloaded || page.dl.state === "failed"
                value: Downloads.statusText(page.dl)
            }

            // Kurzfassung und Beschreibung aus dem Fahrplan, Markdown als StyledText (src/core/richtext)
            SectionHeader {
                text: qsTr("Description")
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
