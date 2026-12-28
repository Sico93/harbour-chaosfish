// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.0
import Sailfish.Silica 1.0

// Alle veröffentlichten Aufzeichnungen der Veranstaltung auf media.ccc.de,
// meistgesehen zuerst (Klickzahl laut media.ccc.de) oder neueste zuerst.
Page {
    id: page
    allowedOrientations: Orientation.All

    property bool byViews: recordingListModel.sortOrder === "views"

    SilicaListView {
        id: list
        anchors.fill: parent
        model: recordingListModel

        PullDownMenu {
            busy: scheduleRepository.busy
            MenuItem {
                text: qsTr("Aktualisieren")
                onClicked: scheduleRepository.refresh()
            }
            MenuItem {
                text: page.byViews ? qsTr("Neueste zuerst") : qsTr("Meistgesehen zuerst")
                onClicked: {
                    recordingListModel.sortOrder = page.byViews ? "newest" : "views"
                    list.positionViewAtBeginning()
                }
            }
        }

        header: PageHeader {
            title: qsTr("Aufzeichnungen")
            description: (page.byViews ? qsTr("Meistgesehen") : qsTr("Neueste zuerst"))
                         + " · " + qsTr("%n Aufzeichnungen", "", list.count)
        }

        delegate: SessionDelegate {
            showDay: true
            showViews: true
        }

        ViewPlaceholder {
            enabled: list.count === 0
            text: qsTr("Noch keine Aufzeichnungen")
            hintText: qsTr("Aufzeichnungen erscheinen hier, sobald media.ccc.de sie veröffentlicht")
        }

        VerticalScrollDecorator { }
    }
}
