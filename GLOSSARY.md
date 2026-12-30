# Chaosfish

Fahrplan, Watchlist und Aufzeichnungen einer CCC-Veranstaltung auf einem Sailfish-Gerät.

Die Oberfläche ist im Code Englisch (ADR-016); _English (UI)_ nennt den englischen Begriff, die deutschen Übersetzungen nutzen die Begriffe hier.

## Fahrplan

**Veranstaltung**:
Eine Konferenz mit eigenem Fahrplan, zum Beispiel der 40C3; in der App ein Konfigurationseintrag.
_Avoid_: Konferenz, Event, Congress (als Oberbegriff)
_English (UI)_: event

**Session**:
Ein einzelner Eintrag im Fahrplan mit eigener guid, gleich welcher Art: Vortrag, Workshop, Self-Organized Session (SoS), Konzert.
_Avoid_: Talk, Event, Eintrag, Lecture, Vortrag
_English (UI)_: session

**Track**:
Die thematische Rubrik einer Session, zum Beispiel „Hardware“; hat eine eigene Farbe.
_Avoid_: Kategorie, Thema
_English (UI)_: track

**Congress-Tag**:
Ein Veranstaltungstag laut Fahrplan, meist von 06:00 bis 06:00 Uhr; Sessions nach Mitternacht gehören zum Vortag.
_Avoid_: Kalendertag, Datum
_English (UI)_: day

**Matrix**:
Ansicht des Fahrplans eines Congress-Tags mit Räumen als Spalten und der Zeit nach unten.
_Avoid_: Raster, Grid, Tabelle
_English (UI)_: matrix

**Raum**:
Der Ort, an dem eine Session stattfindet; kann fehlen.
_Avoid_: Saal, Location, Room
_English (UI)_: room

**Aufzeichnungsstatus**:
Ob eine Session aufgezeichnet wird oder wurde: ja, nein oder unklar; berechnet aus Session, Raum und media.ccc.de.
_Avoid_: Recording-Flag
_English (UI)_: recording status

**Modus**:
Die Nutzungssituation Alle, Remote oder On Event; filtert den Fahrplan und bestimmt die Beginn-Meldungen.
_Avoid_: Filter, Ansicht, Präsenzmodus (gemeint ist On Event)
_English (UI)_: mode (All, Remote, On Event)

## Watchlist und Wiedergabe

**Liste**:
Eine benannte, selbst angelegte oder eingelesene Auswahl von Sessions; lässt sich einzeln teilen.
_Avoid_: Sammlung, Playlist, Ordner
_English (UI)_: list

**Standardliste**:
Die Liste, auf die ein Tipp auf den Stern eine Session legt; es gibt immer genau eine.
_Avoid_: Hauptliste, Favoriten
_English (UI)_: default list

**Markierung**:
Dass eine Session auf mindestens einer Liste steht; Grundlage für Watchlist und Erinnerungen.
_Avoid_: Favorit, Bookmark, Merker
_English (UI)_: on the watchlist; “Add to watchlist”, “Remove from watchlist”

**Watchlist**:
Alle Sessions, die auf mindestens einer Liste stehen, jede nur einmal, automatisch in Bereiche gegliedert.
_Avoid_: Merkliste, Favoritenliste, Gesamtliste
_English (UI)_: watchlist

**Bereich**:
Ein berechneter Abschnitt der Watchlist, zum Beispiel „Demnächst“ oder „Weiterschauen“.
_Avoid_: Kategorie, Tab, Ordner
_English (UI)_: section

**Aufzeichnung**:
Ein veröffentlichtes Video einer Session auf media.ccc.de, in einer oder mehreren Dateien je Sprache und Qualität.
_Avoid_: Recording, Video (für die Gesamtheit)
_English (UI)_: recording

**Download**:
Die auf dem Gerät gespeicherte Datei einer Aufzeichnung in einer gewählten Qualität (HD, SD oder nur Audio), abspielbar ohne Netz; auch der Vorgang des Herunterladens.
_Avoid_: Offline-Kopie, Cache
_English (UI)_: download

**Livestream**:
Die Live-Übertragung aus einem Raum während der Session.
_Avoid_: Stream (allein), Relive
_English (UI)_: livestream

**Fortschritt**:
Die zuletzt erreichte Wiedergabeposition einer Aufzeichnung, bezogen auf ihre Dauer.
_Avoid_: Resume-Punkt, Watch-Progress
_English (UI)_: progress

**Gesehen**:
Zustand einer Session, deren Fortschritt einmal den Schwellwert erreicht hat oder der von Hand so markiert wurde.
_Avoid_: fertig, abgeschlossen
_English (UI)_: watched

**Sicherung**:
Eine Datei mit allen Listen und dem gesamten Fortschritt, die auf ein anderes Gerät mitgenommen und dort eingelesen werden kann.
_Avoid_: Backup (in der Oberfläche), Export-Datei
_English (UI)_: backup

**Weitester Stand**:
Beim Einlesen der Fortschritt, der weiter reicht: „gesehen“ vor jeder Position, sonst die größere Position.
_Avoid_: neuester Stand, Maximum
_English (UI)_: furthest state

## Meldungen

**Vorwarnung**:
Die Meldung zur eingestellten Vorlaufzeit vor Beginn einer markierten Session.
_Avoid_: Reminder, Erinnerung (für diese Meldung allein)
_English (UI)_: reminder

**Startmeldung**:
Die zusätzliche Meldung genau zum Beginn einer markierten Session mit Livestream.
_Avoid_: Live-Benachrichtigung
_English (UI)_: “Live now” / “Now” notification

**Änderungsmeldung**:
Die Meldung, dass sich Raum oder Zeit einer markierten Session geändert haben oder sie ausfällt.
_Avoid_: Update-Hinweis
_English (UI)_: change notification
