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

            SectionHeader { text: qsTr("Ansicht") }

            TextSwitch {
                text: qsTr("Matrix im Querformat")
                description: qsTr("Hochkant zeigt der Fahrplan die Liste, quer die Matrix. Drehen wechselt die Ansicht.")
                checked: uiSettings.matrixInLandscape
                onCheckedChanged: if (checked !== uiSettings.matrixInLandscape) uiSettings.matrixInLandscape = checked
            }

            SectionHeader { text: qsTr("Sprache und Aufzeichnungen") }

            ComboBox {
                id: languageBox
                width: parent.width
                label: qsTr("Sprache")
                description: qsTr("Für Aufzeichnungen und Livestreams. Spricht die Session eine andere Sprache, läuft die Übersetzung, falls es eine gibt; sonst das Original. Im Player lässt sich die Sprache für eine Wiedergabe wechseln.")
                property var codes: ["", "deu", "eng"]
                currentIndex: Math.max(0, codes.indexOf(recordingRepository.preferredLanguage))
                // Nur beim Antippen speichern: currentIndex kann sich beim Aufbau kurz ändern.
                menu: ContextMenu {
                    MenuItem { text: qsTr("Original"); onClicked: recordingRepository.preferredLanguage = "" }
                    MenuItem { text: qsTr("Deutsch"); onClicked: recordingRepository.preferredLanguage = "deu" }
                    MenuItem { text: qsTr("Englisch"); onClicked: recordingRepository.preferredLanguage = "eng" }
                }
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

            SectionHeader { text: qsTr("Sichern") }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.secondaryHighlightColor
                text: qsTr("Alle Listen und der Abspielstatus als Datei im Ordner Dokumente, etwa für ein neues Gerät. Die Datei zeigt, welche Sessions du markiert und angesehen hast: Gib sie nur weiter, wenn das in Ordnung ist. Einzelne Listen teilst du unter Watchlist → Listen.")
            }

            Item { width: 1; height: Theme.paddingMedium }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                width: Theme.buttonWidthMedium
                text: qsTr("Sicherung erstellen")
                onClicked: {
                    var r = backupService.exportBackup()
                    backupResult.text = r.ok ? qsTr("Gespeichert: %1").arg(r.path)
                                             : qsTr("Nicht gespeichert: %1").arg(r.error)
                }
            }

            Item { width: 1; height: Theme.paddingMedium }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                width: Theme.buttonWidthMedium
                // Markierungen gelten nur für Sessions im Fahrplan: erst nach dem Laden einlesen
                enabled: scheduleModel.totalCount > 0
                text: qsTr("Einlesen …")
                onClicked: {
                    var dialog = pageStack.push(Qt.resolvedUrl("BackupImportPage.qml"))
                    dialog.imported.connect(function (text) { backupResult.text = text })
                }
            }

            Item { width: 1; height: Theme.paddingMedium; visible: backupResult.visible }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                visible: scheduleModel.totalCount === 0
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.secondaryHighlightColor
                text: qsTr("Einlesen geht erst, wenn der Fahrplan geladen ist.")
            }

            Label {
                id: backupResult
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                visible: text !== ""
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.highlightColor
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
