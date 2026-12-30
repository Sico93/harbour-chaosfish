// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.0
import Sailfish.Silica 1.0

// Name für eine neue oder umbenannte Liste
Dialog {
    id: dialog
    allowedOrientations: Orientation.All

    property string heading
    property alias name: field.text

    canAccept: field.text.trim() !== ""

    Column {
        width: parent.width

        DialogHeader { title: dialog.heading }

        TextField {
            id: field
            width: parent.width
            focus: true
            label: qsTr("Name of the list")
            placeholderText: label
            EnterKey.enabled: dialog.canAccept
            EnterKey.iconSource: "image://theme/icon-m-enter-accept"
            EnterKey.onClicked: dialog.accept()
        }
    }
}
