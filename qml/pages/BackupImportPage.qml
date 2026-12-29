// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.0
import Sailfish.Silica 1.0

// Sicherung oder geteilte Liste auswählen (ADR-010, ADR-015); die Wahl, wie eingelesen wird,
// trifft ImportDialog. Vorher legt Chaosfish eine eigene Sicherung an.
Page {
    id: page
    allowedOrientations: Orientation.All

    signal imported(string text)

    property var backups: backupService.listBackups()
    property bool done: false

    function resultText(r) {
        if (!r.ok)
            return qsTr("Nicht eingelesen: %1").arg(r.error)
        var parts = [qsTr("%n neue Listen", "", r.newLists), qsTr("%n neu markiert", "", r.newMarks),
                     qsTr("Fortschritt bei %n Sessions übernommen", "", r.progressChanged)]
        if (r.notInSchedule > 0)
            parts.push(qsTr("%n nicht im aktuellen Fahrplan", "", r.notInSchedule))
        if (r.lostMarks > 0)
            parts.push(qsTr("%n Markierungen entfernt", "", r.lostMarks))
        return qsTr("Eingelesen: %1").arg(parts.join(", "))
    }

    // Nach dem Einlesen zurück zur aufrufenden Seite, sobald der Dialog zu ist
    onStatusChanged: if (status === PageStatus.Active && done) pageStack.pop()

    SilicaListView {
        id: list
        anchors.fill: parent
        model: page.backups

        header: Column {
            width: list.width
            PageHeader { title: qsTr("Einlesen") }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.secondaryHighlightColor
                text: qsTr("Sicherungen und geteilte Listen, Dateien „chaosfish…json“ im Ordner %1. Vor dem Einlesen legt Chaosfish eine eigene Sicherung an.").arg(backupService.folder)
            }
            Item { width: 1; height: Theme.paddingMedium }
        }

        delegate: ListItem {
            id: item
            contentHeight: Theme.itemSizeMedium
            onClicked: {
                var info = backupService.inspect(modelData.path)
                if (!info.ok) {
                    page.imported(qsTr("Nicht eingelesen: %1").arg(info.error))
                    pageStack.pop()
                    return
                }
                var path = modelData.path
                var d = pageStack.push(Qt.resolvedUrl("ImportDialog.qml"), { path: path, info: info })
                d.accepted.connect(function () {
                    var takes = d.progressMode === 2 ? d.takeFromFile : []
                    page.imported(page.resultText(backupService.importFile(path, d.listActions, d.progressMode, takes)))
                    page.done = true
                })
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
                    text: modelData.modified
                    font.pixelSize: Theme.fontSizeExtraSmall
                    color: item.highlighted ? Theme.secondaryHighlightColor : Theme.secondaryColor
                }
            }
        }

        ViewPlaceholder {
            enabled: list.count === 0
            text: qsTr("Keine Datei gefunden")
            hintText: qsTr("Die Datei muss im Ordner Dokumente liegen und mit „chaosfish“ beginnen")
        }

        VerticalScrollDecorator { }
    }
}
