// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.0
import Sailfish.Silica 1.0

// Vor dem Teilen oder Speichern fragen, ob der Fortschritt mitgeht (ADR-015)
Dialog {
    id: dialog
    allowedOrientations: Orientation.All

    property string listName
    property bool saveOnly: false
    property alias withProgress: progressSwitch.checked

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height

        Column {
            id: column
            width: parent.width

            DialogHeader {
                title: dialog.saveOnly ? qsTr("Liste speichern") : qsTr("Liste teilen")
                acceptText: dialog.saveOnly ? qsTr("Speichern") : qsTr("Teilen")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: dialog.listName
                wrapMode: Text.Wrap
                color: Theme.highlightColor
                font.pixelSize: Theme.fontSizeLarge
            }

            Item { width: 1; height: Theme.paddingLarge }

            TextSwitch {
                id: progressSwitch
                checked: true
                text: dialog.saveOnly ? qsTr("Fortschritt mitspeichern") : qsTr("Fortschritt mitsenden")
                description: qsTr("Zeigt, welche Sessions dieser Liste du wie weit angesehen hast.")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.secondaryHighlightColor
                text: dialog.saveOnly
                      ? qsTr("Die Datei landet im Ordner Dokumente. Einlesen geht in Chaosfish unter Einstellungen → „Einlesen …“.")
                      : qsTr("Die Datei landet im Ordner Dokumente und lässt sich danach verschicken. Wer sie bekommt, liest sie in Chaosfish unter „Listen“ ein.")
            }
        }
    }
}
