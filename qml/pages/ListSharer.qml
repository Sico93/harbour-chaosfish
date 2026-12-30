// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.0
import Sailfish.Share 1.0

// Liste als Datei in Dokumente schreiben und über den Teilen-Dialog verschicken (ADR-015).
// Dateien teilt Sailfish.Share als Pfad (dokumentierter Weg).
Item {
    id: sharer

    ShareAction {
        id: action
        mimeType: "application/json"
        title: qsTr("Share list")
    }

    // Nur in Dokumente schreiben, ohne Teilen-Dialog. Liefert den Text für die Rückmeldung
    function save(listId, withProgress) {
        var r = backupService.exportList(listId, withProgress)
        return r.ok ? qsTr("Saved: %1").arg(r.path) : qsTr("Not saved: %1").arg(r.error)
    }

    // Liefert den Text für die Rückmeldung
    function share(listId, withProgress) {
        var r = backupService.exportList(listId, withProgress)
        if (!r.ok)
            return qsTr("Not saved: %1").arg(r.error)
        action.resources = [r.path]
        action.trigger()
        return qsTr("Saved: %1").arg(r.path)
    }
}
