// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.0
import Sailfish.Silica 1.0

// Alle markierten Sessions, unabhängig von Modus und Tag (ADR-003, ADR-004).
// Die Bereiche aus ADR-004 (Demnächst, Weiterschauen, …) kommen mit Stufe 0.2.
Page {
    id: page
    allowedOrientations: Orientation.All

    SilicaListView {
        id: list
        anchors.fill: parent
        model: watchlistModel

        header: PageHeader {
            title: qsTr("Watchlist")
            description: qsTr("%n markiert", "", bookmarkStore.count)
        }

        section.property: "day"
        section.delegate: SectionHeader { text: section }

        delegate: SessionDelegate { }

        ViewPlaceholder {
            enabled: list.count === 0
            text: qsTr("Noch nichts markiert")
            hintText: qsTr("Im Fahrplan eine Session lange drücken oder in den Details den Stern antippen")
        }

        VerticalScrollDecorator { }
    }
}
