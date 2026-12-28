// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.0
import Sailfish.Silica 1.0
import "RecordingText.js" as RecordingText

Page {
    id: page
    allowedOrientations: Orientation.All

    function modeIndex(mode) {
        return mode === "remote" ? 1 : (mode === "on_event" ? 2 : 0)
    }

    SilicaListView {
        id: list
        anchors.fill: parent
        model: scheduleModel

        PullDownMenu {
            busy: scheduleRepository.busy
            MenuItem {
                text: qsTr("Aktualisieren")
                onClicked: scheduleRepository.refresh()
            }
        }

        header: Column {
            width: list.width

            PageHeader {
                title: scheduleModel.conferenceTitle || "Chaosfish"
                description: scheduleRepository.statusText
            }

            ComboBox {
                label: qsTr("Modus")
                description: currentIndex === 1 ? qsTr("Aufgezeichnete Sessions, Meldung zum Start")
                           : currentIndex === 2 ? qsTr("Nicht aufgezeichnete Sessions, Raum in der Meldung")
                           : qsTr("Alle Einträge")
                currentIndex: page.modeIndex(scheduleModel.mode)
                menu: ContextMenu {
                    MenuItem { text: qsTr("Alle"); onClicked: scheduleModel.mode = "all" }
                    MenuItem { text: qsTr("Remote"); onClicked: scheduleModel.mode = "remote" }
                    MenuItem { text: qsTr("On Event"); onClicked: scheduleModel.mode = "on_event" }
                }
            }
        }

        section.property: "day"
        section.delegate: SectionHeader { text: section }

        delegate: ListItem {
            id: item
            contentHeight: column.height + 2 * Theme.paddingSmall
            onClicked: pageStack.push(Qt.resolvedUrl("SessionPage.qml"), {
                sessionTitle: model.title,
                subtitle: model.subtitle,
                room: model.room,
                day: model.day,
                startTime: model.startTime,
                endTime: model.endTime,
                persons: model.persons,
                track: model.track,
                languages: model.languages,
                type: model.type,
                sessionState: model.state,
                recordingStatus: model.recordingStatus,
                url: model.url
            })

            Column {
                id: column
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                anchors.verticalCenter: parent.verticalCenter

                Label {
                    width: parent.width
                    text: model.title
                    font.strikeout: model.state === "CANCELED"
                    color: item.highlighted ? Theme.highlightColor : Theme.primaryColor
                    truncationMode: TruncationMode.Fade
                }
                Label {
                    width: parent.width
                    text: model.startTime + "–" + model.endTime
                          + (model.room ? " · " + model.room : "")
                          + " · " + RecordingText.label(model.recordingStatus)
                    font.pixelSize: Theme.fontSizeExtraSmall
                    color: item.highlighted ? Theme.secondaryHighlightColor : Theme.secondaryColor
                    truncationMode: TruncationMode.Fade
                }
            }
        }

        ViewPlaceholder {
            enabled: list.count === 0 && !scheduleRepository.busy
            text: qsTr("Kein Fahrplan")
            hintText: scheduleRepository.statusText || qsTr("Zum Aktualisieren nach unten ziehen")
        }

        VerticalScrollDecorator { }
    }
}
