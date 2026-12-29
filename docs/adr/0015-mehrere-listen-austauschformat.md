---
status: angenommen
---

# ADR-015: Mehrere Listen, Watchlist als Vereinigung, Austauschformat Version 2

**Status:** Angenommen. Löst „eine Markierung, eine Watchlist“ aus ADR-004 ab; die Bereiche aus ADR-004 bleiben. Ergänzt ADR-010 um ein neues Format und neue Import-Regeln.

## Kontext

Gewünscht sind mehrere eigene Listen von Sessions, die sich einzeln teilen lassen, mit Fortschritt. Die Watchlist soll alles zeigen, was auf irgendeiner Liste steht, jede Session nur einmal. Der Fortschritt gilt je Session für alle Listen gemeinsam.

## Entscheidung

### Begriffe und Speicherung

- Eine **Liste** hat eine feste id (UUID), einen Namen und eine Reihenfolge. Genau eine Liste ist die **Standardliste**.
- Die **Watchlist** ist die Vereinigung aller Listen. Eine Session gilt als **markiert**, solange sie auf mindestens einer Liste steht. Erinnerungen und Änderungsmeldungen hängen weiter an der Markierung.
- Der **Fortschritt** bleibt zentral je guid (Tabelle `progress`, ADR-005), unabhängig von Listen.
- Tabellen ab Schema-Version 4:
  - `list(id, name, created_at, position, is_default)`
  - `list_entry(list_id, guid, added_at)`, Primärschlüssel (list_id, guid), gelöscht mit der Liste.
  - `bookmark` bleibt die zentrale Zeile je Session (Vergleichsstand, Meldungen). Sie existiert genau dann, wenn die guid auf mindestens einer Liste steht. `marked_at` ist der Zeitpunkt, zu dem die Session auf die erste Liste kam.
  - Die Migration legt in einer Transaktion die Standardliste „Meine Watchlist“ an und übernimmt alle bisherigen Markierungen.

### Bedienung

- **Stern, nicht markiert:** Ein Tipp legt die Session auf die Standardliste.
- **Stern, markiert:**
  - Steht die Session nur auf der Standardliste, nimmt ein Tipp sie herunter.
  - Steht sie zusätzlich auf anderen Listen, nimmt ein Tipp sie von der Standardliste. Danach öffnet sich die Auswahl „Auf Listen“, um sie auch von anderen Listen zu nehmen.
  - Steht sie nicht auf der Standardliste, öffnet ein Tipp sofort die Auswahl.
- **„Auf Listen …“** (langer Druck auf den Stern in den Details, Eintrag im Kontextmenü einer Zeile): Schalter je Liste.
- **In der Ansicht einer einzelnen Liste** steht im Kontextmenü einer Zeile „Von dieser Liste nehmen“ statt „Markierung entfernen“. Es wirkt nur auf die gezeigte Liste.
- **Standardliste löschen ist gesperrt.** Zuerst muss eine andere Liste Standard werden. Damit gibt es immer mindestens eine Liste.
- Beim Löschen einer Liste verlieren nur die Sessions ihre Markierung, die auf keiner anderen Liste stehen. Ihr Fortschritt bleibt.

### Austauschformat Version 2

```json
{
  "format": "chaosfish",
  "version": 2,
  "kind": "list",
  "exported_at": "2026-12-29T12:00:00Z",
  "lists": [
    { "id": "…uuid…", "name": "Hardware am Tag 2", "created_at": "2026-12-27T09:00:00Z",
      "sessions": [ { "guid": "…", "added_at": "2026-12-27T09:05:00Z" } ] }
  ],
  "sessions": [
    { "guid": "…", "conference": "40c3", "title": "…", "start": "2026-12-28T11:00:00Z",
      "progress": { "position_ms": 1260000, "duration_ms": 3600000,
                    "watched_at": null, "last_watched_at": "2026-12-28T20:30:00Z" } }
  ]
}
```

- `kind`: `"list"` für geteilte Listen, `"backup"` für die vollständige Sicherung (alle Listen, Fortschritt aller Sessions, auch nicht markierter).
- Nur in der Sicherung trägt die Standardliste `"default": true`. Beim Einlesen auf einem anderen Gerät geht sie in die dortige Standardliste, statt eine zweite „Meine Watchlist“ anzulegen.
- `sessions` enthält jede Session nur einmal, auch wenn sie auf mehreren Listen steht. `title` und `start` dienen der Orientierung und der Anzeige von Sessions, die nicht im Fahrplan stehen. `progress` fehlt, wenn es keinen gibt oder er nicht mitgeschickt wird.
- Zeiten in ISO 8601 UTC, Stellen in ms. Neuere Versionen werden abgelehnt.
- Dateien `chaosfish-backup` Version 1 (ADR-010) werden weiter eingelesen. Ihre Markierungen landen auf der Standardliste.

### Export

- Eine einzelne Liste wird als Datei in Dokumente geschrieben und kann über den Teilen-Dialog verschickt werden. Name: `chaosfish-liste-<name>-JJJJ-MM-TT-HHMM.json`, der Name bereinigt.
- Vor dem Export fragt die App, ob der Fortschritt mitgeschickt wird (Standard: ja). Der Fortschritt verrät, was man angesehen hat.
- Die Sicherung enthält den Fortschritt immer.

### Import

Für jede Liste der Datei gilt:
- Unbekannte id: Die Liste wird mit dieser id neu angelegt.
- Bekannte id: Wählbar ist **Zusammenführen** (Sessions dazu, nichts entfernen), **Ersetzen** (Inhalt der Liste wie in der Datei) oder **Als Kopie anlegen** (neue id, Name mit „(Kopie)“). Beim Ersetzen verlieren Sessions, die dadurch auf keiner Liste mehr stehen, ihre Markierung und damit ihre Erinnerungen. Ihr Fortschritt bleibt.

Für den Fortschritt gilt eine Wahl für die ganze Datei, bei Listen und Sicherungen gleich:
- **Weitester Stand** (Standard): „gesehen“ schlägt jede Position. Sonst gewinnt die größere Position, bezogen auf die Dauer, soweit beide sie kennen. Bei Gleichstand bleibt der lokale Stand.
- **Alle aus der Datei:** Der Stand aus der Datei ersetzt Position und Dauer.
- **Einzeln wählen:** Für jede Session, bei der sich die Stände unterscheiden, wird lokal oder Datei gewählt. Vorausgewählt ist der weiteste Stand.
- In allen Fällen geht ein Vermerk „gesehen“ nie verloren. Bei zwei Vermerken zählt der frühere. Fehlt eine Dauer, wird die andere übernommen.

Die Regel „der neuere Stand gewinnt“ aus ADR-010 entfällt damit. Fremde Zeitstempel sagen nichts über das eigene Ansehen.

**Sessions, die nicht im Fahrplan stehen**, werden aufgenommen. Die App legt für sie den Vergleichsstand mit Titel und Beginn aus der Datei an, mit dem eigenen Zustand `IMPORTED`. In der Watchlist erscheinen sie wie „Nicht mehr im Fahrplan“. Dafür gibt es keine Änderungsmeldung. Taucht die Session später im Fahrplan auf, gilt still der Stand aus dem Fahrplan, auch bei anderem Beginn oder Raum. Der Weg aus ADR-008 für Sessions, die wirklich aus dem Fahrplan verschwunden sind, bleibt davon unberührt. Eingelesen werden kann erst, wenn der Fahrplan geladen ist.

Der Import läuft als Ganzes in einer Transaktion. Vorher schreibt die App eine Sicherung im neuen Format nach `sicherung-vor-import.json`.

## Folgen

- Mitgliedschaften stehen getrennt vom Stand der Session. Eine Session auf mehreren Listen hat genau einen Fortschritt und genau einen Vergleichsstand.
- Eine geteilte Liste ist eine Kopie, keine Synchronisation. Wer eine aktualisierte Liste erneut einliest, wählt Zusammenführen oder Ersetzen.
- Für eine einzelne Liste gibt es eine eigene Ansicht mit denselben Bereichen wie in der Watchlist.
