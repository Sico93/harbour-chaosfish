// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.0
import Sailfish.Silica 1.0

// Tracks im Fahrplan ein- und ausblenden. Gilt nicht für die Watchlist:
// Markierte Sessions bleiben dort immer sichtbar.
Page {
    id: page
    allowedOrientations: Orientation.All

    function allKeys() {
        var keys = []
        var tracks = scheduleModel.tracks
        for (var i = 0; i < tracks.length; ++i)
            keys.push(tracks[i].key)
        return keys
    }

    SilicaListView {
        id: list
        anchors.fill: parent
        model: scheduleModel.tracks

        PullDownMenu {
            MenuItem {
                text: qsTr("Hide all")
                onClicked: scheduleModel.hiddenTracks = page.allKeys()
            }
            MenuItem {
                text: qsTr("Show all")
                onClicked: scheduleModel.showAllTracks()
            }
        }

        header: PageHeader {
            title: qsTr("Tracks")
            description: scheduleModel.hiddenTracks.length > 0
                         ? qsTr("%n hidden", "", scheduleModel.hiddenTracks.length)
                         : qsTr("All visible")
        }

        delegate: ListItem {
            id: item
            contentHeight: Theme.itemSizeSmall
            onClicked: scheduleModel.setTrackHidden(modelData.key, !modelData.hidden)

            Rectangle {
                id: dot
                x: Theme.horizontalPageMargin
                anchors.verticalCenter: parent.verticalCenter
                width: Theme.iconSizeExtraSmall
                height: width
                radius: width / 2
                color: modelData.color !== "" ? modelData.color : "transparent"
                border.width: modelData.color !== "" ? 0 : 1
                border.color: Theme.secondaryColor
                opacity: modelData.hidden ? 0.3 : 1
            }

            Label {
                anchors {
                    left: dot.right
                    leftMargin: Theme.paddingMedium
                    right: toggle.left
                    verticalCenter: parent.verticalCenter
                }
                text: modelData.name
                color: modelData.hidden ? Theme.secondaryColor
                                        : (item.highlighted ? Theme.highlightColor : Theme.primaryColor)
                font.strikeout: modelData.hidden
                truncationMode: TruncationMode.Fade
            }

            Label {
                id: toggle
                anchors {
                    right: parent.right
                    rightMargin: Theme.horizontalPageMargin
                    verticalCenter: parent.verticalCenter
                }
                text: modelData.hidden ? qsTr("off") : qsTr("%n session(s)", "", modelData.count)
                color: Theme.secondaryColor
                font.pixelSize: Theme.fontSizeExtraSmall
            }
        }

        ViewPlaceholder {
            enabled: list.count === 0
            text: qsTr("No tracks")
            hintText: qsTr("The schedule does not contain any tracks yet")
        }

        VerticalScrollDecorator { }
    }
}
