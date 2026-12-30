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
                title: dialog.saveOnly ? qsTr("Save list") : qsTr("Share list")
                acceptText: dialog.saveOnly ? qsTr("Save") : qsTr("Share")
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
                text: dialog.saveOnly ? qsTr("Save progress too") : qsTr("Send progress too")
                description: qsTr("Shows how far you have watched the sessions on this list.")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.secondaryHighlightColor
                text: dialog.saveOnly
                      ? qsTr("The file goes to the Documents folder. To import it in Chaosfish, go to Settings → “Import …”.")
                      : qsTr("The file goes to the Documents folder and can be sent from there. Whoever receives it imports it in Chaosfish under “Lists”.")
            }
        }
    }
}
