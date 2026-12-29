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
                title: dialog.info.kind === "backup" ? qsTr("Sicherung einlesen") : qsTr("Liste einlesen")
                acceptText: qsTr("Einlesen")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.highlightColor
                text: {
                    var parts = [qsTr("%n Listen", "", (dialog.info.lists || []).length),
                                 qsTr("%n Sessions", "", dialog.info.sessions || 0)]
                    if (dialog.info.progress > 0)
                        parts.push(qsTr("Fortschritt bei %n", "", dialog.info.progress))
                    var s = parts.join(" · ")
                    if (dialog.info.exportedAt)
                        s += "\n" + qsTr("Erstellt %1").arg(dialog.info.exportedAt)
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
                text: qsTr("%n Sessions stehen nicht im aktuellen Fahrplan. Sie kommen als „Nicht mehr im Fahrplan“ auf die Liste, ohne Meldungen.", "", dialog.info.notInSchedule || 0)
            }

            SectionHeader { text: qsTr("Listen") }

            Repeater {
                model: dialog.info.lists || []

                Column {
                    width: column.width

                    ComboBox {
                        visible: modelData.exists
                        width: parent.width
                        label: modelData.name
                        description: modelData.localName === modelData.name
                                     ? qsTr("Gibt es schon (%n Sessions in der Datei)", "", modelData.count)
                                     : qsTr("Gibt es schon als „%1“ (%2 Sessions in der Datei)").arg(modelData.localName).arg(modelData.count)
                        currentIndex: 0
                        menu: ContextMenu {
                            MenuItem { text: qsTr("Zusammenführen"); onClicked: dialog.setAction(modelData.id, 0) }
                            MenuItem { text: qsTr("Ersetzen"); onClicked: dialog.setAction(modelData.id, 1) }
                            MenuItem { text: qsTr("Als Kopie anlegen"); onClicked: dialog.setAction(modelData.id, 2) }
                        }
                    }
                    Label {
                        visible: modelData.exists && dialog.listActions[modelData.id] === 1
                        x: Theme.horizontalPageMargin
                        width: parent.width - 2 * Theme.horizontalPageMargin
                        wrapMode: Text.Wrap
                        font.pixelSize: Theme.fontSizeExtraSmall
                        color: Theme.secondaryHighlightColor
                        text: qsTr("Sessions, die nur auf dieser Liste stehen und in der Datei fehlen, verlieren ihre Markierung und ihre Erinnerungen. Der Fortschritt bleibt.")
                    }
                    DetailItem {
                        visible: !modelData.exists
                        label: modelData.name
                        value: qsTr("neu, %n Sessions", "", modelData.count)
                    }
                }
            }

            SectionHeader {
                visible: dialog.info.progress > 0
                text: qsTr("Fortschritt")
            }

            ComboBox {
                visible: dialog.info.progress > 0
                width: parent.width
                label: qsTr("Übernehmen")
                description: dialog.progressMode === 0 ? qsTr("„Gesehen“ vor jeder Position, sonst die größere Position")
                           : dialog.progressMode === 1 ? qsTr("Auch wenn er weniger weit ist; „gesehen“ bleibt immer")
                           : qsTr("Für jede Session mit anderem Stand: an = Stand aus der Datei")
                menu: ContextMenu {
                    MenuItem { text: qsTr("Weitester Stand"); onClicked: dialog.progressMode = 0 }
                    MenuItem { text: qsTr("Alle aus der Datei"); onClicked: dialog.progressMode = 1 }
                    MenuItem { text: qsTr("Einzeln wählen"); onClicked: dialog.progressMode = 2 }
                }
            }

            Label {
                visible: dialog.progressMode === 2 && (dialog.info.differing || []).length === 0
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.secondaryHighlightColor
                text: qsTr("Kein Unterschied zum lokalen Stand")
            }

            Repeater {
                model: dialog.progressMode === 2 ? (dialog.info.differing || []) : []

                TextSwitch {
                    text: modelData.title
                    description: qsTr("Lokal: %1 · Datei: %2").arg(modelData.localText).arg(modelData.fileText)
                    checked: dialog.takeFromFile.indexOf(modelData.guid) >= 0
                    automaticCheck: false
                    onClicked: dialog.setTake(modelData.guid, !checked)
                }
            }
        }

        VerticalScrollDecorator { }
    }
}
