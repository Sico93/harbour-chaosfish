// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.0
import Sailfish.Silica 1.0

// Eigene Listen (ADR-015). Die Watchlist zeigt alle zusammen, jede Session einmal.
Page {
    id: page
    allowedOrientations: Orientation.All

    property var lists: bookmarkStore.listsRevision >= 0 ? bookmarkStore.listModel() : []
    property string resultText

    function askName(heading, current, done) {
        var d = pageStack.push(Qt.resolvedUrl("NameDialog.qml"), { heading: heading, name: current })
        d.accepted.connect(function () { done(d.name) })
    }

    function rename(listId, current) {
        askName(qsTr("Liste umbenennen"), current, function (name) { bookmarkStore.renameList(listId, name) })
    }

    function share(listId, name, saveOnly) {
        var d = pageStack.push(Qt.resolvedUrl("ShareListDialog.qml"), { listName: name, saveOnly: saveOnly })
        d.accepted.connect(function () {
            page.resultText = saveOnly ? sharer.save(listId, d.withProgress) : sharer.share(listId, d.withProgress)
        })
    }

    ListSharer { id: sharer }

    SilicaListView {
        id: view
        anchors.fill: parent
        model: page.lists

        PullDownMenu {
            MenuItem {
                text: qsTr("Liste einlesen …")
                enabled: scheduleModel.totalCount > 0
                onClicked: {
                    var p = pageStack.push(Qt.resolvedUrl("BackupImportPage.qml"))
                    p.imported.connect(function (text) { page.resultText = text })
                }
            }
            MenuItem {
                text: qsTr("Neue Liste …")
                onClicked: page.askName(qsTr("Neue Liste"), "", function (name) { bookmarkStore.createList(name) })
            }
        }

        header: Column {
            width: view.width
            PageHeader {
                title: qsTr("Listen")
                description: qsTr("Watchlist: %n Sessions", "", bookmarkStore.count)
            }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                visible: page.resultText !== ""
                text: page.resultText
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.highlightColor
            }
            Item { width: 1; height: Theme.paddingSmall; visible: page.resultText !== "" }
        }

        delegate: ListItem {
            id: item
            contentHeight: Theme.itemSizeMedium
            onClicked: pageStack.push(Qt.resolvedUrl("WatchlistPage.qml"), { listId: modelData.id })

            menu: Component {
                ContextMenu {
                    MenuItem {
                        text: qsTr("Teilen …")
                        onDelayedClick: page.share(modelData.id, modelData.name, false)
                    }
                    MenuItem {
                        text: qsTr("Speichern …")
                        onDelayedClick: page.share(modelData.id, modelData.name, true)
                    }
                    MenuItem {
                        text: qsTr("Umbenennen …")
                        onDelayedClick: page.rename(modelData.id, modelData.name)
                    }
                    MenuItem {
                        visible: !modelData.isDefault
                        text: qsTr("Als Standardliste")
                        // Erst nach dem Zuklappen: Die Änderung baut die Zeilen neu auf, auch die mit dem Menü
                        onDelayedClick: bookmarkStore.setDefaultList(modelData.id)
                    }
                    MenuItem {
                        visible: !modelData.isDefault
                        text: qsTr("Löschen")
                        onClicked: {
                            var id = modelData.id
                            item.remorseAction(qsTr("Liste wird gelöscht"), function () { bookmarkStore.deleteList(id) })
                        }
                    }
                }
            }

            Column {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                anchors.verticalCenter: parent.verticalCenter
                Label {
                    width: parent.width
                    text: modelData.name
                    truncationMode: TruncationMode.Fade
                    color: item.highlighted ? Theme.highlightColor : Theme.primaryColor
                }
                Label {
                    width: parent.width
                    text: modelData.isDefault ? qsTr("Standardliste · %n Sessions", "", modelData.count)
                                              : qsTr("%n Sessions", "", modelData.count)
                    font.pixelSize: Theme.fontSizeExtraSmall
                    color: item.highlighted ? Theme.secondaryHighlightColor : Theme.secondaryColor
                }
            }
        }

        VerticalScrollDecorator { }
    }
}
