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

            PageHeader { title: qsTr("Settings") }

            SectionHeader { text: qsTr("Reminders for sessions on the watchlist") }

            TextSwitch {
                text: qsTr("Remind")
                description: qsTr("Warning before the start; in the modes Remote and All also “Live now” at the start if there is a livestream")
                checked: reminderService.remindersEnabled
                onCheckedChanged: if (checked !== reminderService.remindersEnabled) reminderService.remindersEnabled = checked
            }

            Slider {
                width: parent.width
                enabled: reminderService.remindersEnabled
                label: qsTr("Lead time")
                minimumValue: 0
                maximumValue: 60
                stepSize: 5
                value: reminderService.leadMinutes
                valueText: value === 0 ? qsTr("only at the start") : qsTr("%1 min").arg(value)
                onDownChanged: if (!down) reminderService.leadMinutes = value
            }

            SectionHeader { text: qsTr("Changes") }

            TextSwitch {
                text: qsTr("Notify about changes")
                description: qsTr("New time, cancellation or no longer in the schedule. Room changes only in the mode On Event.")
                checked: reminderService.changesEnabled
                onCheckedChanged: if (checked !== reminderService.changesEnabled) reminderService.changesEnabled = checked
            }

            SectionHeader { text: qsTr("View") }

            TextSwitch {
                text: qsTr("Matrix in landscape")
                description: qsTr("In portrait the schedule shows the list, in landscape the matrix. Rotating switches the view.")
                checked: uiSettings.matrixInLandscape
                onCheckedChanged: if (checked !== uiSettings.matrixInLandscape) uiSettings.matrixInLandscape = checked
            }

            // Sprache der Oberfläche (ADR-016); die Liste kommt aus den installierten Übersetzungen
            ComboBox {
                id: appLanguageBox
                width: parent.width
                label: qsTr("App language")
                description: qsTr("Takes effect after restarting Chaosfish. Translations are welcome, see CONTRIBUTING.md on GitHub.")
                currentIndex: {
                    var langs = uiSettings.languages
                    for (var i = 0; i < langs.length; ++i) {
                        if (langs[i].code === uiSettings.language)
                            return i + 1
                    }
                    return 0
                }
                menu: ContextMenu {
                    MenuItem { text: qsTr("System language"); onClicked: uiSettings.language = "" }
                    Repeater {
                        model: uiSettings.languages
                        MenuItem {
                            text: modelData.name
                            onClicked: uiSettings.language = modelData.code
                        }
                    }
                }
            }

            SectionHeader { text: qsTr("Recordings and livestreams") }

            ComboBox {
                id: languageBox
                width: parent.width
                label: qsTr("Audio language")
                description: qsTr("For recordings and livestreams. If the session is in another language, the translation plays if there is one; otherwise the original. In the player you can change the language for one playback.")
                property var codes: ["", "deu", "eng"]
                currentIndex: Math.max(0, codes.indexOf(recordingRepository.preferredLanguage))
                // Nur beim Antippen speichern: currentIndex kann sich beim Aufbau kurz ändern.
                menu: ContextMenu {
                    MenuItem { text: qsTr("Original"); onClicked: recordingRepository.preferredLanguage = "" }
                    MenuItem { text: qsTr("German"); onClicked: recordingRepository.preferredLanguage = "deu" }
                    MenuItem { text: qsTr("English"); onClicked: recordingRepository.preferredLanguage = "eng" }
                }
            }

            ComboBox {
                width: parent.width
                label: qsTr("Download quality")
                description: qsTr("Downloads stay inside Chaosfish and are removed when you uninstall it. A one-hour session takes roughly 1 GB in HD, 300 MB in SD and 60 MB as audio. Downloads also run over mobile data.")
                property var codes: ["hd", "sd", "audio"]
                currentIndex: Math.max(0, codes.indexOf(downloadService.quality))
                menu: ContextMenu {
                    MenuItem { text: qsTr("HD"); onClicked: downloadService.quality = "hd" }
                    MenuItem { text: qsTr("SD"); onClicked: downloadService.quality = "sd" }
                    MenuItem { text: qsTr("Audio only"); onClicked: downloadService.quality = "audio" }
                }
            }

            Slider {
                width: parent.width
                label: qsTr("Counts as watched from")
                minimumValue: 80
                maximumValue: 100
                stepSize: 0.5
                value: bookmarkStore.watchedThreshold
                valueText: value.toLocaleString(Qt.locale(), "f", 1) + " %"
                onDownChanged: if (!down) bookmarkStore.watchedThreshold = value
            }

            SectionHeader { text: qsTr("Backup") }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.secondaryHighlightColor
                text: qsTr("All lists and the playback state as a file in the Documents folder, e.g. for a new device. The file shows which sessions you put on your watchlist and watched: only pass it on if that is fine with you. To share single lists, go to Watchlist → Lists.")
            }

            Item { width: 1; height: Theme.paddingMedium }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                width: Theme.buttonWidthMedium
                text: qsTr("Create backup")
                onClicked: {
                    var r = backupService.exportBackup()
                    backupResult.text = r.ok ? qsTr("Saved: %1").arg(r.path)
                                             : qsTr("Not saved: %1").arg(r.error)
                }
            }

            Item { width: 1; height: Theme.paddingMedium }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                width: Theme.buttonWidthMedium
                // Markierungen gelten nur für Sessions im Fahrplan: erst nach dem Laden einlesen
                enabled: scheduleModel.totalCount > 0
                text: qsTr("Import …")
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
                text: qsTr("Importing is possible once the schedule is loaded.")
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
                text: qsTr("Notifications only arrive while Chaosfish is open or minimised. After closing the app there are no reminders. In sleep mode a notification may also arrive a few minutes late.")
            }
        }

        VerticalScrollDecorator { }
    }
}
