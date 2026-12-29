// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.0
import Sailfish.Silica 1.0

// Alle markierten Sessions, unabhängig von Modus und Tag (ADR-003), nach Bereichen (ADR-004):
// Läuft jetzt, Demnächst, Weiterschauen, Bereit zum Ansehen, Wartet auf Aufzeichnung, Vorbei, Gesehen.
// Mit listId nur eine Liste (ADR-015), sonst die Watchlist: alle Listen, jede Session einmal.
Page {
    id: page
    allowedOrientations: Orientation.All

    property string listId
    property var sourceModel: listId === "" ? watchlistModel : listModel
    property string listName: bookmarkStore.listsRevision >= 0 && listId !== "" ? bookmarkStore.listName(listId) : ""
    property string resultText

    Component.onCompleted: if (listId !== "") listSelection.listId = listId

    ListSharer { id: sharer }

    function durationText(minutes) {
        if (minutes < 60)
            return qsTr("noch %n min", "", minutes)
        var h = Math.floor(minutes / 60)
        var m = minutes % 60
        return m > 0 ? qsTr("noch %1 h %2 min").arg(h).arg(m) : qsTr("noch %1 h").arg(h)
    }

    // Die Watchlist baut sich neu auf, wenn eine Session beginnt oder endet oder Fortschritt
    // dazukommt. Vorher die oberste Session merken und danach wieder hinscrollen.
    property string anchorGuid

    function topGuid() {
        var y = Math.max(list.contentY, list.originY + (list.headerItem ? list.headerItem.height : 0))
        var row = list.indexAt(list.width / 2, y + 1)
        return row >= 0 ? page.sourceModel.guidAt(row) : ""
    }

    Connections {
        target: page.sourceModel
        onModelAboutToBeReset: page.anchorGuid = list.atYBeginning ? "" : page.topGuid()
        onModelReset: if (page.anchorGuid !== "") positionTimer.restart()
    }

    Timer {
        id: positionTimer
        interval: 0
        onTriggered: {
            var row = page.sourceModel.rowForGuid(page.anchorGuid)
            page.anchorGuid = ""
            if (row >= 0)
                list.positionViewAtIndex(row, ListView.Beginning)
        }
    }

    SilicaListView {
        id: list
        anchors.fill: parent
        model: page.sourceModel

        PullDownMenu {
            MenuItem {
                visible: page.listId === ""
                text: qsTr("Listen")
                onClicked: pageStack.push(Qt.resolvedUrl("ListsPage.qml"))
            }
            MenuItem {
                visible: page.listId !== ""
                text: qsTr("Teilen …")
                onClicked: {
                    var d = pageStack.push(Qt.resolvedUrl("ShareListDialog.qml"), { listName: page.listName })
                    d.accepted.connect(function () { page.resultText = sharer.share(page.listId, d.withProgress) })
                }
            }
            MenuItem {
                visible: page.listId !== ""
                text: qsTr("Speichern …")
                onClicked: {
                    var d = pageStack.push(Qt.resolvedUrl("ShareListDialog.qml"), { listName: page.listName, saveOnly: true })
                    d.accepted.connect(function () { page.resultText = sharer.save(page.listId, d.withProgress) })
                }
            }
        }

        header: Column {
            width: list.width

            PageHeader {
                title: page.listId === "" ? qsTr("Watchlist") : page.listName
                description: page.listId === ""
                             ? qsTr("%n markiert, alle Listen", "", bookmarkStore.count)
                             : qsTr("%n Sessions", "", bookmarkStore.listsRevision >= 0 ? bookmarkStore.listCount(page.listId) : 0)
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

            // Gesamtfortschritt über alle markierten Sessions mit Aufzeichnung
            ProgressBar {
                property var summary: page.sourceModel.recordingSummary
                width: parent.width
                visible: summary.count > 0
                minimumValue: 0
                maximumValue: 1
                value: summary.fraction || 0
                valueText: Math.round((summary.fraction || 0) * 100) + " %"
                label: qsTr("%1 von %n Aufzeichnungen gesehen", "", summary.count || 0).arg(summary.watchedCount || 0)
                       + (summary.remainingMinutes > 0 ? " · " + page.durationText(summary.remainingMinutes) : "")
            }
        }

        section.property: "watchSection"
        section.delegate: SectionHeader { text: section }

        delegate: SessionDelegate { showDay: true; listId: page.listId }

        ViewPlaceholder {
            enabled: list.count === 0
            text: page.listId === "" ? qsTr("Noch nichts markiert") : qsTr("Liste ist leer")
            hintText: page.listId === "" ? qsTr("Im Fahrplan eine Session lange drücken oder in den Details den Stern antippen")
                                         : qsTr("In den Details einer Session den Stern lange drücken und die Liste wählen")
        }

        VerticalScrollDecorator { }
    }
}
