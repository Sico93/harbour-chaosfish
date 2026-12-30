// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.0
import Sailfish.Silica 1.0
import "Playback.js" as Playback
import "Downloads.js" as Downloads

// Heruntergeladene, laufende und wartende Downloads (ADR-013). Die Liste baut sich nur neu auf,
// wenn ein Eintrag dazukommt, fertig wird oder verschwindet; den Fortschritt liest jede Zeile selbst.
Page {
    id: page
    allowedOrientations: Orientation.All

    property string storageText: downloadService.count >= 0
                                 ? qsTr("%1 GB used · %2 GB free")
                                   .arg(downloadService.usedGigabytes().toLocaleString(Qt.locale(), "f", 1))
                                   .arg(downloadService.freeGigabytes().toLocaleString(Qt.locale(), "f", 1))
                                 : ""

    SilicaListView {
        id: list
        anchors.fill: parent
        model: downloadService.items

        header: PageHeader {
            title: qsTr("Downloads")
            description: page.storageText
        }

        ViewPlaceholder {
            enabled: list.count === 0
            text: qsTr("No downloads")
            hintText: qsTr("Download a recording from its session page, for example for the trip home.")
        }

        delegate: ListItem {
            id: item
            contentHeight: Theme.itemSizeMedium
            property string guid: modelData.guid
            property string title: modelData.title || ""
            property var d: downloadService.revision >= 0 ? downloadService.info(guid) : modelData

            function play() {
                Playback.playRecording(item.guid, item.title, "")
            }

            onClicked: {
                if (d.state === "done")
                    play()
                else
                    Playback.openSession(guid)
            }

            menu: Component {
                ContextMenu {
                    MenuItem {
                        visible: item.d.state === "done"
                        text: qsTr("Play")
                        onClicked: item.play()
                    }
                    MenuItem {
                        text: qsTr("Session details")
                        onClicked: Playback.openSession(item.guid)
                    }
                    MenuItem {
                        visible: item.d.state === "loading" || item.d.state === "queued"
                        text: qsTr("Cancel download")
                        onDelayedClick: downloadService.cancel(item.guid)
                    }
                    MenuItem {
                        visible: item.d.state === "done"
                        text: qsTr("Delete download")
                        onDelayedClick: item.remorseAction(qsTr("Deleting download"), function() {
                            downloadService.remove(item.guid)
                        })
                    }
                }
            }

            Column {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                anchors.verticalCenter: parent.verticalCenter

                Label {
                    width: parent.width
                    text: item.title
                    truncationMode: TruncationMode.Fade
                    color: item.highlighted ? Theme.highlightColor : Theme.primaryColor
                }
                Label {
                    width: parent.width
                    text: Downloads.statusText(item.d)
                    truncationMode: TruncationMode.Fade
                    font.pixelSize: Theme.fontSizeExtraSmall
                    color: item.d.state === "failed" ? Theme.errorColor
                                                     : (item.highlighted ? Theme.secondaryHighlightColor : Theme.secondaryColor)
                }
            }
        }

        VerticalScrollDecorator { }
    }
}
