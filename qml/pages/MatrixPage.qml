// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.0
import Sailfish.Silica 1.0
import "Playback.js" as Playback

// Fahrplan als Matrix wie auf der Fahrplan-Website: Räume als Spalten, Zeit nach unten.
// Es gelten Modus, „Unklare ausblenden“ und der Track-Filter, nicht die Suche.
// Raumnamen oben und Uhrzeiten links laufen beim Verschieben mit.
// Hängt rechts am Fahrplan (pushAttached) und lebt deshalb mit ihm: Die Matrix wird nur gebaut,
// solange die Seite sichtbar ist; Änderungen im Hintergrund merken und beim Aktivieren nachholen.
Page {
    id: page
    allowedOrientations: Orientation.All

    property int day: 0
    property bool dirty: true
    property bool dayChosenByUser: false
    property var mx: ({ rooms: [], sessions: [], hours: [], gridStartUtc: 0, endUtc: 0 })

    property real pxPerMinute: 2.6 * Theme.pixelRatio
    property real columnWidth: 200 * Theme.pixelRatio
    property real timeWidth: 56 * Theme.pixelRatio
    property real headerHeight: Theme.itemSizeExtraSmall
    property real gridStart: mx.gridStartUtc || 0
    property int hours: mx.hours.length

    function yFor(utc) {
        return (utc - gridStart) / 60 * pxPerMinute
    }

    function reload() {
        if (status !== PageStatus.Active && status !== PageStatus.Activating) {
            dirty = true
            return
        }
        dirty = false
        mx = scheduleModel.matrix(day)
    }

    function scrollToNow() {
        var now = clock.now
        var y = now > gridStart && now < mx.endUtc ? yFor(now) - grid.height / 3 : 0
        flick.contentY = Math.max(0, Math.min(y, flick.contentHeight - flick.height))
    }

    function chooseDay() {
        var d = scheduleModel.dayIndexForTime(clock.now)
        if (d <= 0)
            d = scheduleModel.dayIndex
        if (d <= 0 && scheduleModel.days.length > 0)
            d = scheduleModel.days[0].index
        day = d
    }

    onDayChanged: {
        dirty = true
        reload()
        flick.contentX = 0
        scrollTimer.restart()
    }

    // Einstellung „Matrix im Querformat“: hochkant gedreht zurück zur Liste
    onIsLandscapeChanged: {
        if (uiSettings.matrixInLandscape && page.status === PageStatus.Active && !page.isLandscape)
            pageStack.navigateBack()
    }

    onStatusChanged: {
        if (status !== PageStatus.Activating)
            return
        var before = day
        if (!dayChosenByUser)
            chooseDay()
        if (day === before && dirty)
            reload()
    }

    // Nach dem Aufbau der Blöcke scrollen (Qt 5.6 kennt kein Qt.callLater).
    Timer {
        id: scrollTimer
        interval: 0
        onTriggered: page.scrollToNow()
    }

    // Markieren meldet das Model nur für sichtbare Zeilen; hier also direkt am Speicher horchen.
    Connections {
        target: bookmarkStore
        onMarkedChanged: page.reload()
    }

    Connections {
        target: scheduleModel
        onScheduleChanged: page.reload()
        onCountChanged: page.reload()   // Modus, Tracks
        onDataChanged: page.reload()    // Markierung
    }

    Column {
        id: top
        width: parent.width

        PageHeader {
            title: qsTr("Matrix")
            description: qsTr("%n Sessions", "", page.mx.sessions.length)
        }

        ComboBox {
            id: dayCombo
            label: qsTr("Tag")
            menu: ContextMenu {
                Repeater {
                    model: scheduleModel.days
                    MenuItem {
                        text: modelData.label
                        onClicked: {
                            page.dayChosenByUser = true
                            page.day = modelData.index
                        }
                    }
                }
            }
            currentIndex: {
                var days = scheduleModel.days
                for (var i = 0; i < days.length; ++i)
                    if (days[i].index === page.day)
                        return i
                return -1
            }
        }
    }

    Item {
        id: grid
        anchors { top: top.bottom; left: parent.left; right: parent.right; bottom: parent.bottom }
        clip: true

        // Raumnamen
        Item {
            id: roomHeader
            anchors { left: parent.left; leftMargin: page.timeWidth; right: parent.right; top: parent.top }
            height: page.headerHeight
            clip: true

            Row {
                x: -flick.contentX
                Repeater {
                    model: page.mx.rooms
                    Item {
                        width: page.columnWidth
                        height: page.headerHeight
                        Label {
                            x: Theme.paddingSmall
                            width: parent.width - 2 * Theme.paddingSmall
                            anchors.verticalCenter: parent.verticalCenter
                            text: modelData.name
                            color: Theme.highlightColor
                            font.pixelSize: Theme.fontSizeExtraSmall
                            font.bold: true
                            truncationMode: TruncationMode.Fade
                        }
                    }
                }
            }
        }

        // Uhrzeiten
        Item {
            id: timeColumn
            anchors { left: parent.left; top: roomHeader.bottom; bottom: parent.bottom }
            width: page.timeWidth
            clip: true

            Item {
                y: -flick.contentY
                Repeater {
                    model: page.mx.hours
                    Label {
                        y: index * 60 * page.pxPerMinute
                        x: Theme.paddingSmall
                        text: modelData
                        color: Theme.secondaryColor
                        font.pixelSize: Theme.fontSizeTiny
                    }
                }
            }
        }

        SilicaFlickable {
            id: flick
            anchors { left: timeColumn.right; top: roomHeader.bottom; right: parent.right; bottom: parent.bottom }
            contentWidth: page.mx.rooms.length * page.columnWidth
            contentHeight: page.hours * 60 * page.pxPerMinute
            flickableDirection: Flickable.HorizontalAndVerticalFlick
            clip: true

            // Stundenlinien
            Repeater {
                model: page.hours
                Rectangle {
                    y: index * 60 * page.pxPerMinute
                    width: flick.contentWidth
                    height: 1
                    color: Theme.rgba(Theme.primaryColor, 0.1)
                }
            }

            // Sessions
            Repeater {
                model: page.mx.sessions

                BackgroundItem {
                    id: block
                    x: modelData.room * page.columnWidth + 1
                    y: page.yFor(modelData.startUtc) + 1
                    width: page.columnWidth - 2
                    height: Math.max(Theme.paddingLarge, page.yFor(modelData.endUtc) - page.yFor(modelData.startUtc) - 2)
                    clip: true

                    property bool running: clock.now >= modelData.startUtc && clock.now < modelData.endUtc
                    property color baseColor: modelData.trackColor !== "" ? modelData.trackColor : Theme.highlightBackgroundColor

                    onClicked: Playback.openSession(modelData.guid)
                    onPressAndHold: bookmarkStore.toggle(modelData.guid)

                    Rectangle {
                        anchors.fill: parent
                        color: Theme.rgba(block.baseColor, block.running ? 0.45 : 0.22)
                        border.width: block.running ? 2 : 0
                        border.color: Theme.highlightColor
                    }
                    Rectangle {
                        width: Theme.paddingSmall / 2
                        height: parent.height
                        color: block.baseColor
                    }

                    Column {
                        x: Theme.paddingSmall
                        y: Theme.paddingSmall / 2
                        width: parent.width - 2 * Theme.paddingSmall

                        Label {
                            width: parent.width
                            text: (modelData.marked ? "★ " : "") + modelData.title
                            font.pixelSize: Theme.fontSizeTiny
                            font.strikeout: modelData.state === "CANCELED"
                            color: block.highlighted ? Theme.highlightColor : Theme.primaryColor
                            wrapMode: Text.Wrap
                            maximumLineCount: Math.max(1, Math.floor((block.height - Theme.fontSizeTiny) / (Theme.fontSizeTiny * 1.2)))
                            elide: Text.ElideRight
                        }
                        Label {
                            width: parent.width
                            visible: block.height > 3 * Theme.fontSizeTiny
                            text: modelData.startTime + "–" + modelData.endTime
                            font.pixelSize: Theme.fontSizeTiny
                            color: Theme.secondaryColor
                        }
                    }
                }
            }

            // Jetzt-Linie
            Rectangle {
                visible: clock.now > page.gridStart && clock.now < page.mx.endUtc
                y: page.yFor(clock.now)
                width: flick.contentWidth
                height: 2
                color: Theme.highlightColor
            }

            HorizontalScrollDecorator { }
            VerticalScrollDecorator { }
        }
    }

    Label {
        anchors.centerIn: grid
        width: parent.width - 2 * Theme.horizontalPageMargin
        visible: page.mx.sessions.length === 0
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        text: qsTr("Keine Sessions an diesem Tag. Modus oder Track-Filter ändern.")
        color: Theme.secondaryHighlightColor
        font.pixelSize: Theme.fontSizeLarge
    }
}
