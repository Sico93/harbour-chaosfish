// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.0
import Sailfish.Silica 1.0

// „Auf Listen“ (ADR-015): eine Session auf beliebige Listen legen oder von ihnen nehmen.
Page {
    id: page
    allowedOrientations: Orientation.All

    property string guid
    property string sessionTitle: scheduleModel.sessionDetails(guid).title || watchlistModel.sessionDetails(guid).title || ""
    // Bindung an listsRevision: nach jeder Änderung neu lesen
    property var lists: bookmarkStore.listsRevision >= 0 ? bookmarkStore.listModel() : []

    SilicaListView {
        id: view
        anchors.fill: parent
        model: page.lists

        PullDownMenu {
            MenuItem {
                text: qsTr("New list …")
                onClicked: {
                    var d = pageStack.push(Qt.resolvedUrl("NameDialog.qml"), { heading: qsTr("New list") })
                    d.accepted.connect(function () {
                        var id = bookmarkStore.createList(d.name)
                        if (id !== "")
                            bookmarkStore.setOnList(page.guid, id, true)
                    })
                }
            }
        }

        header: PageHeader {
            title: qsTr("On lists")
            description: page.sessionTitle
        }

        delegate: TextSwitch {
            text: modelData.name
            description: modelData.isDefault ? qsTr("Default list · %n session(s)", "", modelData.count)
                                             : qsTr("%n session(s)", "", modelData.count)
            checked: bookmarkStore.listsRevision >= 0 && bookmarkStore.isOnList(page.guid, modelData.id)
            automaticCheck: false
            onClicked: bookmarkStore.setOnList(page.guid, modelData.id, !checked)
        }

        VerticalScrollDecorator { }
    }
}
