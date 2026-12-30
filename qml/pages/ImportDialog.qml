// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.0
import Sailfish.Silica 1.0

// Einlesen einer Liste oder Sicherung (ADR-015): je vorhandener Liste Zusammenführen,
// Ersetzen oder Kopie; beim Fortschritt weitester Stand, alles aus der Datei oder einzeln.
Dialog {
    id: dialog
    allowedOrientations: Orientation.All

    property string path
    property var info: ({})
    // Ergebnis der Auswahl, ausgelesen von der aufrufenden Seite
    property var listActions: ({})
    property int progressMode: 0
    property var takeFromFile: []

    // Immer ein neues Objekt zuweisen, sonst melden die Bindungen keine Änderung
    function setAction(id, action) {
        var a = {}
        for (var k in listActions)
            a[k] = listActions[k]
        a[id] = action
        listActions = a
    }

    function setTake(guid, on) {
        var t = takeFromFile.slice()
        var i = t.indexOf(guid)
        if (on && i < 0)
            t.push(guid)
        if (!on && i >= 0)
            t.splice(i, 1)
        takeFromFile = t
    }

    Component.onCompleted: {
        var t = []
        var d = info.differing || []
        for (var i = 0; i < d.length; ++i)
            if (d[i].fileIsFurther)
                t.push(d[i].guid)
        takeFromFile = t
    }

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        Column {
            id: column
            width: parent.width

            DialogHeader {
                title: dialog.info.kind === "backup" ? qsTr("Import backup") : qsTr("Import list")
                acceptText: qsTr("Import")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.highlightColor
                text: {
                    var parts = [qsTr("%n list(s)", "", (dialog.info.lists || []).length),
                                 qsTr("%n session(s)", "", dialog.info.sessions || 0)]
                    if (dialog.info.progress > 0)
                        parts.push(qsTr("Progress for %n", "", dialog.info.progress))
                    var s = parts.join(" · ")
                    if (dialog.info.exportedAt)
                        s += "\n" + qsTr("Created %1").arg(dialog.info.exportedAt)
                    return s
                }
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                visible: dialog.info.notInSchedule > 0
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.secondaryHighlightColor
                text: qsTr("%n session(s) are not in the current schedule. They are added to the list as “No longer in the schedule”, without notifications.", "", dialog.info.notInSchedule || 0)
            }

            SectionHeader { text: qsTr("Lists") }

            Repeater {
                model: dialog.info.lists || []

                Column {
                    width: column.width

                    ComboBox {
                        visible: modelData.exists
                        width: parent.width
                        label: modelData.name
                        description: modelData.localName === modelData.name
                                     ? qsTr("Already exists (%n session(s) in the file)", "", modelData.count)
                                     : qsTr("Already exists as “%1” (%2 sessions in the file)").arg(modelData.localName).arg(modelData.count)
                        currentIndex: 0
                        menu: ContextMenu {
                            MenuItem { text: qsTr("Merge"); onClicked: dialog.setAction(modelData.id, 0) }
                            MenuItem { text: qsTr("Replace"); onClicked: dialog.setAction(modelData.id, 1) }
                            MenuItem { text: qsTr("Create as copy"); onClicked: dialog.setAction(modelData.id, 2) }
                        }
                    }
                    Label {
                        visible: modelData.exists && dialog.listActions[modelData.id] === 1
                        x: Theme.horizontalPageMargin
                        width: parent.width - 2 * Theme.horizontalPageMargin
                        wrapMode: Text.Wrap
                        font.pixelSize: Theme.fontSizeExtraSmall
                        color: Theme.secondaryHighlightColor
                        text: qsTr("Sessions that are only on this list and missing from the file lose their watchlist entry and their reminders. Progress is kept.")
                    }
                    DetailItem {
                        visible: !modelData.exists
                        label: modelData.name
                        value: qsTr("new, %n session(s)", "", modelData.count)
                    }
                }
            }

            SectionHeader {
                visible: dialog.info.progress > 0
                text: qsTr("Progress")
            }

            ComboBox {
                visible: dialog.info.progress > 0
                width: parent.width
                label: qsTr("Take over")
                description: dialog.progressMode === 0 ? qsTr("“Watched” beats any position, otherwise the larger position")
                           : dialog.progressMode === 1 ? qsTr("Even if it is less far along; “watched” always stays")
                           : qsTr("For each session with a different state: on = state from the file")
                menu: ContextMenu {
                    MenuItem { text: qsTr("Furthest state"); onClicked: dialog.progressMode = 0 }
                    MenuItem { text: qsTr("All from the file"); onClicked: dialog.progressMode = 1 }
                    MenuItem { text: qsTr("Choose individually"); onClicked: dialog.progressMode = 2 }
                }
            }

            Label {
                visible: dialog.progressMode === 2 && (dialog.info.differing || []).length === 0
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.secondaryHighlightColor
                text: qsTr("No difference from the local state")
            }

            Repeater {
                model: dialog.progressMode === 2 ? (dialog.info.differing || []) : []

                TextSwitch {
                    text: modelData.title
                    description: qsTr("Local: %1 · File: %2").arg(modelData.localText).arg(modelData.fileText)
                    checked: dialog.takeFromFile.indexOf(modelData.guid) >= 0
                    automaticCheck: false
                    onClicked: dialog.setTake(modelData.guid, !checked)
                }
            }
        }

        VerticalScrollDecorator { }
    }
}
