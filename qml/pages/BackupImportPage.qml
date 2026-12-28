// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.0
import Sailfish.Silica 1.0

// Sicherung auswählen und einlesen (ADR-010). Führt zusammen: Markierungen kommen dazu,
// beim Abspielstatus gewinnt der neuere Stand, „gesehen“ geht nie verloren.
Page {
    id: page
    allowedOrientations: Orientation.All

    signal imported(string text)

    property var backups: backupService.listBackups()
    property string selectedPath
    property var info: ({})

    function resultText(r) {
        if (!r.ok)
            return qsTr("Nicht eingelesen: %1").arg(r.error)
        var parts = [qsTr("%n neu markiert", "", r.newMarks),
                     qsTr("Abspielstatus bei %n Sessions übernommen", "", r.progressChanged)]
        if (r.skippedMarks > 0)
            parts.push(qsTr("%n Markierungen nicht im aktuellen Fahrplan", "", r.skippedMarks))
        return qsTr("Eingelesen: %1").arg(parts.join(", "))
    }

    SilicaListView {
        id: list
        anchors.fill: parent
        model: page.backups

        header: Column {
            width: list.width
            PageHeader { title: qsTr("Sicherung einlesen") }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.secondaryHighlightColor
                text: qsTr("Dateien „chaosfish…json“ im Ordner %1. Vorhandene Markierungen und der Abspielstatus bleiben erhalten; vorher legt Chaosfish eine eigene Sicherung an.").arg(backupService.folder)
            }
            Item { width: 1; height: Theme.paddingMedium }
        }

        delegate: ListItem {
            id: item
            contentHeight: Theme.itemSizeMedium
            onClicked: {
                page.selectedPath = modelData.path
                page.info = backupService.inspect(modelData.path)
                if (!page.info.ok) {
                    page.imported(qsTr("Nicht eingelesen: %1").arg(page.info.error))
                    pageStack.pop()
                    return
                }
                remorse.execute(item, qsTr("%1 Markierungen, %2× Abspielstatus einlesen")
                                .arg(page.info.marks).arg(page.info.progress), function () {
                    page.imported(page.resultText(backupService.importBackup(page.selectedPath)))
                    pageStack.pop()
                }, 5000)
            }

            RemorseItem { id: remorse }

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
            text: qsTr("Keine Sicherung gefunden")
            hintText: qsTr("Die Datei muss im Ordner Dokumente liegen und mit „chaosfish“ beginnen")
        }

        VerticalScrollDecorator { }
    }
}
