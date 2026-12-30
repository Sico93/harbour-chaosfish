// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.0
import Sailfish.Silica 1.0

Page {
    id: page
    allowedOrientations: Orientation.All

    property bool positioned: false
    property bool pendingNow: false   // nächste Positionierung: aktuelle Uhrzeit
    property string anchorGuid: ""    // sonst: diese Session wieder oben zeigen
    property bool skipAnchor: false   // Suche: Treffer von oben zeigen statt Position halten

    // Sprungmarke „Jetzt läuft …“ über der Zeile, zu der „Jetzt“ springt.
    // modelGeneration zählt Resets (Tag, Filter, Suche), clock.now tickt alle 30 s.
    property int modelGeneration: 0
    property string nowGuid: modelGeneration >= 0 && clock.now > 0 ? scheduleModel.nowGuid(clock.now) : ""

    function nowUtc() {
        return Math.floor(Date.now() / 1000)
    }

    // Zum aktuellen Congress-Tag und zur aktuellen Uhrzeit springen.
    function goToNow() {
        pendingNow = true
        var day = scheduleModel.dayIndexForTime(nowUtc())
        if (day > 0)
            scheduleModel.dayIndex = day
        positionTimer.restart()
    }

    // Oberste sichtbare Session, ohne den Listenkopf.
    function topGuid() {
        var y = Math.max(list.contentY, list.originY + (list.headerItem ? list.headerItem.height : 0))
        var row = list.indexAt(list.width / 2, y + 1)
        return row >= 0 ? scheduleModel.guidAt(row) : ""
    }

    function modeIndex(mode) {
        return mode === "remote" ? 1 : (mode === "on_event" ? 2 : 0)
    }

    function dayComboIndex() {
        var days = scheduleModel.days
        for (var i = 0; i < days.length; ++i) {
            if (days[i].index === scheduleModel.dayIndex)
                return i + 1
        }
        return 0
    }

    // Nach einem Model-Reset erst im nächsten Durchlauf positionieren (Qt 5.6 kennt kein Qt.callLater).
    Timer {
        id: positionTimer
        interval: 0
        onTriggered: {
            var row = -1
            if (page.pendingNow)
                row = scheduleModel.rowForTime(page.nowUtc())
            else if (page.anchorGuid !== "")
                row = scheduleModel.rowForGuid(page.anchorGuid)
            page.pendingNow = false
            page.anchorGuid = ""
            if (row >= 0)
                list.positionViewAtIndex(row, ListView.Beginning)
        }
    }

    // Ein Model-Reset (Aktualisieren, Filter) setzt die Liste an den Anfang.
    // Deshalb vorher die oberste Session merken und danach wieder hinscrollen.
    Connections {
        target: scheduleModel
        onModelAboutToBeReset: {
            if (!page.pendingNow && !page.skipAnchor)
                page.anchorGuid = page.topGuid()
            page.skipAnchor = false
        }
        onModelReset: {
            page.modelGeneration++
            positionTimer.restart()
        }
        onScheduleChanged: {
            if (!page.positioned && scheduleModel.totalCount > 0) {
                page.positioned = true
                page.goToNow()
            }
        }
    }

    // Matrix rechts anhängen: Wisch von rechts öffnet sie, von links nach rechts zurück.
    // Nach push einer anderen Seite ist sie nicht mehr angehängt, deshalb bei jedem Aktivieren prüfen.
    onStatusChanged: {
        if (status === PageStatus.Active && pageStack.nextPage(page) === null)
            pageStack.pushAttached(Qt.resolvedUrl("MatrixPage.qml"))
        // Start im Querformat: gleich in die Matrix, aber nur einmal, damit
        // ein Wisch zurück zur Liste nicht sofort wieder umschaltet.
        if (status === PageStatus.Active && !startChecked) {
            startChecked = true
            followOrientation()
        }
    }

    // Einstellung „Matrix im Querformat“: Nur das Drehen wechselt, nicht der Wisch zurück.
    property bool startChecked: false
    function followOrientation() {
        if (uiSettings.matrixInLandscape && page.status === PageStatus.Active
                && page.isLandscape && pageStack.nextPage(page) !== null)
            pageStack.navigateForward()
    }
    onIsLandscapeChanged: followOrientation()

    Component.onCompleted: {
        if (scheduleModel.totalCount > 0) {
            positioned = true
            goToNow()
        }
    }

    SilicaListView {
        id: list
        anchors.fill: parent
        model: scheduleModel

        PullDownMenu {
            busy: scheduleRepository.busy
            MenuItem {
                text: qsTr("Refresh")
                onClicked: scheduleRepository.refresh()
            }
            MenuItem {
                text: qsTr("Now")
                // Erst nach dem Zuklappen springen: Das Zurückfedern des Menüs setzt
                // die Liste sonst wieder an den Anfang.
                onDelayedClick: page.goToNow()
            }
            MenuItem {
                text: qsTr("Livestreams")
                onClicked: pageStack.push(Qt.resolvedUrl("LivestreamsPage.qml"))
            }
            MenuItem {
                text: qsTr("Recordings")
                onClicked: pageStack.push(Qt.resolvedUrl("RecordingsPage.qml"))
            }
            MenuItem {
                text: qsTr("Downloads (%1)").arg(downloadService.count)
                onClicked: pageStack.push(Qt.resolvedUrl("DownloadsPage.qml"))
            }
            MenuItem {
                text: qsTr("Watchlist (%1)").arg(bookmarkStore.count)
                onClicked: pageStack.push(Qt.resolvedUrl("WatchlistPage.qml"))
            }
        }

        PushUpMenu {
            MenuItem {
                text: qsTr("Settings")
                onClicked: pageStack.push(Qt.resolvedUrl("SettingsPage.qml"))
            }
            MenuItem {
                text: qsTr("About Chaosfish")
                onClicked: pageStack.push(Qt.resolvedUrl("AboutPage.qml"))
            }
        }

        header: Column {
            width: list.width

            PageHeader {
                title: scheduleModel.conferenceTitle || "Chaosfish"
                description: scheduleRepository.statusText
            }

            ComboBox {
                label: qsTr("Mode")
                description: currentIndex === 1 ? qsTr("Recorded sessions, notification at the start")
                           : currentIndex === 2 ? qsTr("Sessions that are not recorded, room in the notification")
                           : qsTr("All sessions")
                currentIndex: page.modeIndex(scheduleModel.mode)
                menu: ContextMenu {
                    MenuItem { text: qsTr("All"); onClicked: scheduleModel.mode = "all" }
                    MenuItem { text: qsTr("Remote"); onClicked: scheduleModel.mode = "remote" }
                    MenuItem { text: qsTr("On Event"); onClicked: scheduleModel.mode = "on_event" }
                }
            }

            TextSwitch {
                visible: scheduleModel.mode === "remote"
                text: qsTr("Hide unclear recordings")
                description: qsTr("Shows only sessions that will certainly or probably be recorded")
                checked: scheduleModel.hideUnknown
                onCheckedChanged: {
                    if (checked !== scheduleModel.hideUnknown)
                        scheduleModel.hideUnknown = checked
                }
            }

            ComboBox {
                id: dayCombo
                label: qsTr("Day")
                visible: scheduleModel.days.length > 0
                currentIndex: page.dayComboIndex()

                // Nach einer Auswahl setzt Silica currentIndex selbst und das Binding ist weg;
                // "Jetzt" und ein neuer Fahrplan ändern den Tag aber auch.
                Connections {
                    target: scheduleModel
                    onDayIndexChanged: dayCombo.currentIndex = page.dayComboIndex()
                    onScheduleChanged: dayCombo.currentIndex = page.dayComboIndex()
                }
                menu: ContextMenu {
                    MenuItem {
                        text: qsTr("All days")
                        onClicked: scheduleModel.dayIndex = 0
                    }
                    Repeater {
                        model: scheduleModel.days
                        MenuItem {
                            text: modelData.label
                            onClicked: scheduleModel.dayIndex = modelData.index
                        }
                    }
                }
            }

            ValueButton {
                label: qsTr("Tracks")
                value: scheduleModel.hiddenTracks.length === 0 ? qsTr("all")
                       : qsTr("%n hidden", "", scheduleModel.hiddenTracks.length)
                onClicked: pageStack.push(Qt.resolvedUrl("TrackFilterPage.qml"))
            }

            SearchField {
                width: parent.width
                placeholderText: qsTr("Search: title, person, room, track")
                text: scheduleModel.searchText
                onTextChanged: {
                    if (text !== scheduleModel.searchText) {
                        page.skipAnchor = true
                        scheduleModel.searchText = text
                    }
                }
                EnterKey.iconSource: "image://theme/icon-m-enter-close"
                EnterKey.onClicked: focus = false
            }
        }

        section.property: "day"
        section.delegate: SectionHeader { text: section }

        delegate: Column {
            width: list.width

            SectionHeader {
                visible: model.guid === page.nowGuid
                text: clock.now >= model.startUtc ? qsTr("Running now …") : qsTr("Up next")
            }

            SessionDelegate { }
        }

        ViewPlaceholder {
            enabled: list.count === 0 && !scheduleRepository.busy
            text: scheduleModel.totalCount > 0 ? qsTr("No matching sessions") : qsTr("No schedule")
            hintText: scheduleModel.totalCount > 0 ? qsTr("Change the filter or the search")
                                                   : (scheduleRepository.statusText || qsTr("Pull down to refresh"))
        }

        VerticalScrollDecorator { }
    }
}
