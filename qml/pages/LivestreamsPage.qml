// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.0
import Sailfish.Silica 1.0
import "Playback.js" as Playback

// Was gerade auf streaming.media.ccc.de läuft: je Raum ein Vorschaubild, die laufende
// Session mit Fortschritt und die nächste. Antippen spielt den Stream in HD ab.
Page {
    id: page
    allowedOrientations: Orientation.All

    property double now: Date.now() / 1000

    // Nur abfragen, solange diese Seite oder der Player vorn ist (siehe harbour-chaosfish.qml).
    property bool wantsLivestreams: true

    // Zusätzlich beim Öffnen sofort abfragen, unabhängig von der Steuerung im Fenster.
    onStatusChanged: {
        if (status === PageStatus.Active)
            livestreamRepository.refresh()
    }

    Timer {
        interval: 30 * 1000
        repeat: true
        running: page.status === PageStatus.Active && Qt.application.active
        triggeredOnStart: true
        onTriggered: page.now = Date.now() / 1000
    }

    function groupName(group) {
        if (group === "Main Halls")
            return qsTr("Hauptsäle")
        if (group === "Other")
            return qsTr("Weitere Bühnen")
        return group
    }

    function specialText(special, title) {
        if (special === "daychange")
            return qsTr("Tageswechsel")
        if (special === "gap" || special === "pause")
            return qsTr("Pause")
        return title || special
    }

    function play(row, audioOnly, translated) {
        var r = livestreamModel.get(row)
        var url = audioOnly ? (translated ? r.translatedAudioUrl : r.audioUrl)
                            : (translated ? r.translatedVideoUrl : r.videoUrl)
        if (!url)
            return
        pageStack.push(Qt.resolvedUrl("PlayerPage.qml"), {
            source: url,
            audioOnly: audioOnly,
            roomSlug: r.slug,
            translated: translated,
            poster: r.poster
        })
    }

    SilicaListView {
        id: list
        anchors.fill: parent
        model: livestreamModel

        PullDownMenu {
            busy: livestreamRepository.busy
            MenuItem {
                text: qsTr("Aktualisieren")
                onClicked: livestreamRepository.refresh()
            }
        }

        header: PageHeader {
            title: qsTr("Livestreams")
            description: livestreamRepository.statusText || livestreamModel.conferenceTitle
        }

        section.property: "group"
        section.delegate: SectionHeader { text: page.groupName(section) }

        delegate: ListItem {
            id: item
            contentHeight: Math.max(thumbnail.height, info.height) + 2 * Theme.paddingMedium
            enabled: model.videoUrl !== "" || model.audioUrl !== ""

            property bool isSession: model.currentGuid !== ""
            property real progress: model.currentEndUtc > model.currentStartUtc
                                    ? Math.max(0, Math.min(1, (page.now - model.currentStartUtc)
                                                              / (model.currentEndUtc - model.currentStartUtc)))
                                    : 0

            // Antippen: nach der Spracheinstellung, ggf. gleich die Übersetzung (ADR-012)
            onClicked: page.play(index, false, Playback.wantsTranslation(livestreamModel.get(index)))

            menu: Component {
                ContextMenu {
                    MenuItem {
                        visible: model.audioUrl !== ""
                        text: qsTr("Nur Ton")
                        onClicked: page.play(index, true, false)
                    }
                    MenuItem {
                        visible: model.translatedVideoUrl !== ""
                        text: qsTr("Mit Übersetzung")
                        onClicked: page.play(index, false, true)
                    }
                    MenuItem {
                        visible: item.isSession
                        text: qsTr("Details zur Session")
                        onClicked: Playback.openSession(model.currentGuid)
                    }
                    MenuItem {
                        visible: item.isSession
                        text: model.currentMarked ? qsTr("Markierung entfernen") : qsTr("Laufende Session markieren")
                        onClicked: bookmarkStore.toggle(model.currentGuid)
                    }
                    MenuItem {
                        visible: model.link !== ""
                        text: qsTr("Im Browser öffnen")
                        onClicked: Qt.openUrlExternally(model.link)
                    }
                }
            }

            Rectangle {
                id: thumbnail
                x: Theme.horizontalPageMargin
                y: Theme.paddingMedium
                width: Math.round((page.isPortrait ? 0.42 : 0.3) * page.width)
                height: Math.round(width * 9 / 16)
                color: Theme.rgba(Theme.highlightBackgroundColor, 0.1)

                Image {
                    anchors.fill: parent
                    // Das Bild auf dem Server wird laufend erneuert; der Zähler erzwingt neues Laden.
                    source: model.thumb !== "" ? model.thumb + "?g=" + livestreamRepository.generation : ""
                    fillMode: Image.PreserveAspectCrop
                    cache: false
                    asynchronous: true
                    smooth: true
                    opacity: status === Image.Ready ? 1 : 0
                    Behavior on opacity { FadeAnimation { } }
                }

                Rectangle {
                    anchors { left: parent.left; bottom: parent.bottom; right: parent.right }
                    height: nameLabel.height + Theme.paddingSmall
                    color: Theme.rgba("black", 0.55)

                    Label {
                        id: nameLabel
                        anchors { left: parent.left; leftMargin: Theme.paddingSmall; verticalCenter: parent.verticalCenter }
                        width: parent.width - 2 * Theme.paddingSmall
                        text: model.name
                        color: "white"
                        font.pixelSize: Theme.fontSizeExtraSmall
                        font.bold: true
                        truncationMode: TruncationMode.Fade
                    }
                }
            }

            Column {
                id: info
                anchors {
                    left: thumbnail.right
                    leftMargin: Theme.paddingMedium
                    right: parent.right
                    rightMargin: Theme.horizontalPageMargin
                    top: thumbnail.top
                }
                spacing: Theme.paddingSmall / 2

                Label {
                    width: parent.width
                    text: item.isSession ? model.currentTitle
                                         : (model.currentStartUtc > 0 ? page.specialText(model.currentSpecial, model.currentTitle)
                                                                      : qsTr("Kein Programm"))
                    color: item.isSession ? (item.highlighted ? Theme.highlightColor : Theme.primaryColor)
                                          : Theme.secondaryColor
                    font.pixelSize: Theme.fontSizeSmall
                    wrapMode: Text.Wrap
                    maximumLineCount: 3
                    elide: Text.ElideRight
                }
                Label {
                    width: parent.width
                    visible: text !== ""
                    text: item.isSession ? [model.currentSpeaker, model.currentMarked ? "★" : ""]
                                           .filter(function (s) { return s !== "" }).join(" ")
                                         : ""
                    color: item.highlighted ? Theme.secondaryHighlightColor : Theme.secondaryColor
                    font.pixelSize: Theme.fontSizeExtraSmall
                    truncationMode: TruncationMode.Fade
                }

                Item {
                    width: parent.width
                    height: Theme.paddingSmall + timeLabel.height
                    visible: model.currentStart !== ""

                    Rectangle {
                        id: progressTrack
                        y: Theme.paddingSmall / 2
                        width: parent.width
                        height: Math.max(2, Theme.paddingSmall / 2)
                        radius: height / 2
                        color: Theme.rgba(Theme.primaryColor, 0.15)

                        Rectangle {
                            width: parent.width * item.progress
                            height: parent.height
                            radius: parent.radius
                            color: model.currentTrackColor !== "" ? model.currentTrackColor : Theme.highlightColor
                        }
                    }
                    Label {
                        id: timeLabel
                        anchors.top: progressTrack.bottom
                        text: model.currentStart + "–" + model.currentEnd
                        color: Theme.secondaryColor
                        font.pixelSize: Theme.fontSizeTiny
                    }
                }

                Label {
                    width: parent.width
                    visible: model.nextTitle !== "" && model.nextSpecial === ""
                    text: qsTr("Danach %1: %2").arg(model.nextStart).arg(model.nextTitle)
                    color: Theme.secondaryColor
                    font.pixelSize: Theme.fontSizeExtraSmall
                    truncationMode: TruncationMode.Fade
                }
            }
        }

        BusyIndicator {
            anchors.centerIn: parent
            size: BusyIndicatorSize.Large
            running: list.count === 0 && livestreamRepository.busy
        }

        ViewPlaceholder {
            enabled: list.count === 0 && !livestreamRepository.busy
            text: qsTr("Zurzeit keine Livestreams")
            hintText: livestreamRepository.statusText || qsTr("Zum Aktualisieren nach unten ziehen")
        }

        VerticalScrollDecorator { }
    }
}
