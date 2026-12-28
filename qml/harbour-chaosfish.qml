// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.0
import Sailfish.Silica 1.0
import "pages"

ApplicationWindow {
    // Livestreams nur abfragen, solange eine Seite sie zeigt und die App im Vordergrund ist.
    Binding {
        target: livestreamRepository
        property: "active"
        value: Qt.application.active && pageStack.currentPage !== null
               && pageStack.currentPage.wantsLivestreams === true
    }

    initialPage: Component { SchedulePage { } }
    cover: Qt.resolvedUrl("cover/CoverPage.qml")
    allowedOrientations: defaultAllowedOrientations
}
