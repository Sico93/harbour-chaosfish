// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.0
import Sailfish.Silica 1.0

Page {
    id: page
    allowedOrientations: Orientation.All

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        Column {
            id: column
            width: parent.width

            PageHeader { title: qsTr("Einstellungen") }

            SectionHeader { text: qsTr("Erinnerungen an markierte Sessions") }

            TextSwitch {
                text: qsTr("Erinnern")
                description: qsTr("Vorwarnung vor Beginn; in den Modi Remote und Alle zusätzlich „Jetzt live“ zum Beginn, wenn es einen Livestream gibt")
                checked: reminderService.remindersEnabled
                onCheckedChanged: if (checked !== reminderService.remindersEnabled) reminderService.remindersEnabled = checked
            }

            Slider {
                width: parent.width
                enabled: reminderService.remindersEnabled
                label: qsTr("Vorlaufzeit")
                minimumValue: 0
                maximumValue: 60
                stepSize: 5
                value: reminderService.leadMinutes
                valueText: value === 0 ? qsTr("nur zum Beginn") : qsTr("%1 min").arg(value)
                onDownChanged: if (!down) reminderService.leadMinutes = value
            }

            SectionHeader { text: qsTr("Änderungen") }

            TextSwitch {
                text: qsTr("Änderungen melden")
                description: qsTr("Neue Zeit, Ausfall oder nicht mehr im Fahrplan. Raumänderungen nur im Modus On Event.")
                checked: reminderService.changesEnabled
                onCheckedChanged: if (checked !== reminderService.changesEnabled) reminderService.changesEnabled = checked
            }

            SectionHeader { text: qsTr("Aufzeichnungen") }

            ComboBox {
                id: languageBox
                width: parent.width
                label: qsTr("Sprache")
                description: qsTr("Fehlt die Sprache als eigene Datei, läuft das Original.")
                property var codes: ["", "deu", "eng"]
                currentIndex: Math.max(0, codes.indexOf(recordingRepository.preferredLanguage))
                menu: ContextMenu {
                    MenuItem { text: qsTr("Original") }
                    MenuItem { text: qsTr("Deutsch") }
                    MenuItem { text: qsTr("Englisch") }
                }
                onCurrentIndexChanged: recordingRepository.preferredLanguage = codes[currentIndex]
            }

            Slider {
                width: parent.width
                label: qsTr("Gilt als gesehen ab")
                minimumValue: 80
                maximumValue: 100
                stepSize: 0.5
                value: bookmarkStore.watchedThreshold
                valueText: value.toLocaleString(Qt.locale(), "f", 1) + " %"
                onDownChanged: if (!down) bookmarkStore.watchedThreshold = value
            }

            Item { width: 1; height: Theme.paddingLarge }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.secondaryHighlightColor
                text: qsTr("Meldungen kommen nur, solange Chaosfish geöffnet oder minimiert ist. Nach dem Schließen der App gibt es keine Erinnerungen. Auch im Ruhezustand kann eine Meldung einige Minuten später kommen.")
            }
        }

        VerticalScrollDecorator { }
    }
}
