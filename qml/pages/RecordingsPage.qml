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
                text: qsTr("Refresh")
                onClicked: scheduleRepository.refresh()
            }
            MenuItem {
                text: page.byViews ? qsTr("Newest first") : qsTr("Most viewed first")
                onClicked: {
                    recordingListModel.sortOrder = page.byViews ? "newest" : "views"
                    list.positionViewAtBeginning()
                }
            }
        }

        header: PageHeader {
            title: qsTr("Recordings")
            description: (page.byViews ? qsTr("Most viewed") : qsTr("Newest first"))
                         + " · " + qsTr("%n recording(s)", "", list.count)
        }

        delegate: SessionDelegate {
            showDay: true
            showViews: true
        }

        ViewPlaceholder {
            enabled: list.count === 0
            text: qsTr("No recordings yet")
            hintText: qsTr("Recordings appear here as soon as media.ccc.de publishes them")
        }

        VerticalScrollDecorator { }
    }
}
