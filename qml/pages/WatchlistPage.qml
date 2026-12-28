// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.0
import Sailfish.Silica 1.0

// Alle markierten Sessions, unabhängig von Modus und Tag (ADR-003), nach Bereichen (ADR-004):
// Läuft jetzt, Demnächst, Weiterschauen, Bereit zum Ansehen, Wartet auf Aufzeichnung, Vorbei, Gesehen.
Page {
    id: page
    allowedOrientations: Orientation.All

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
        return row >= 0 ? watchlistModel.guidAt(row) : ""
    }

    Connections {
        target: watchlistModel
        onModelAboutToBeReset: page.anchorGuid = list.atYBeginning ? "" : page.topGuid()
        onModelReset: if (page.anchorGuid !== "") positionTimer.restart()
    }

    Timer {
        id: positionTimer
        interval: 0
        onTriggered: {
            var row = watchlistModel.rowForGuid(page.anchorGuid)
            page.anchorGuid = ""
            if (row >= 0)
                list.positionViewAtIndex(row, ListView.Beginning)
        }
    }

    SilicaListView {
        id: list
        anchors.fill: parent
        model: watchlistModel

        header: Column {
            width: list.width

            PageHeader {
                title: qsTr("Watchlist")
                description: qsTr("%n markiert", "", bookmarkStore.count)
            }

            // Gesamtfortschritt über alle markierten Sessions mit Aufzeichnung
            ProgressBar {
                property var summary: watchlistModel.recordingSummary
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

        delegate: SessionDelegate { showDay: true }

        ViewPlaceholder {
            enabled: list.count === 0
            text: qsTr("Noch nichts markiert")
            hintText: qsTr("Im Fahrplan eine Session lange drücken oder in den Details den Stern antippen")
        }

        VerticalScrollDecorator { }
    }
}
