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
            return qsTr("Not imported: %1").arg(r.error)
        var parts = [qsTr("%n new list(s)", "", r.newLists), qsTr("%n newly added", "", r.newMarks),
                     qsTr("Progress taken over for %n session(s)", "", r.progressChanged)]
        if (r.notInSchedule > 0)
            parts.push(qsTr("%n not in the current schedule", "", r.notInSchedule))
        if (r.lostMarks > 0)
            parts.push(qsTr("%n removed from the watchlist", "", r.lostMarks))
        return qsTr("Imported: %1").arg(parts.join(", "))
    }

    // Nach dem Einlesen zurück zur aufrufenden Seite, sobald der Dialog zu ist
    onStatusChanged: if (status === PageStatus.Active && done) pageStack.pop()

    SilicaListView {
        id: list
        anchors.fill: parent
        model: page.backups

        header: Column {
            width: list.width
            PageHeader { title: qsTr("Import") }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.secondaryHighlightColor
                text: qsTr("Backups and shared lists, files “chaosfish…json” in the folder %1. Before importing, Chaosfish makes a backup of its own.").arg(backupService.folder)
            }
            Item { width: 1; height: Theme.paddingMedium }
        }

        delegate: ListItem {
            id: item
            contentHeight: Theme.itemSizeMedium
            onClicked: {
                var info = backupService.inspect(modelData.path)
                if (!info.ok) {
                    page.imported(qsTr("Not imported: %1").arg(info.error))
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
            text: qsTr("No file found")
            hintText: qsTr("The file must be in the Documents folder and its name must start with “chaosfish”")
        }

        VerticalScrollDecorator { }
    }
}
