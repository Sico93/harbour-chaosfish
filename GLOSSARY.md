# Chaosfish

Fahrplan, Watchlist und Aufzeichnungen einer CCC-Veranstaltung auf einem Sailfish-Gerät.

## Fahrplan

**Veranstaltung**:
Eine Konferenz mit eigenem Fahrplan, zum Beispiel der 40C3; in der App ein Konfigurationseintrag.
_Avoid_: Konferenz, Event, Congress (als Oberbegriff)

**Session**:
Ein einzelner Eintrag im Fahrplan mit eigener guid, gleich welcher Art: Vortrag, Workshop, Self-Organized Session (SoS), Konzert.
_Avoid_: Talk, Event, Eintrag, Lecture, Vortrag

**Track**:
Die thematische Rubrik einer Session, zum Beispiel „Hardware“; hat eine eigene Farbe.
_Avoid_: Kategorie, Thema

**Congress-Tag**:
Ein Veranstaltungstag laut Fahrplan, meist von 06:00 bis 06:00 Uhr; Sessions nach Mitternacht gehören zum Vortag.
_Avoid_: Kalendertag, Datum

**Matrix**:
Ansicht des Fahrplans eines Congress-Tags mit Räumen als Spalten und der Zeit nach unten.
_Avoid_: Raster, Grid, Tabelle

**Raum**:
Der Ort, an dem eine Session stattfindet; kann fehlen.
_Avoid_: Saal, Location, Room

**Aufzeichnungsstatus**:
Ob eine Session aufgezeichnet wird oder wurde: ja, nein oder unklar; berechnet aus Session, Raum und media.ccc.de.
_Avoid_: Recording-Flag

**Modus**:
Die Nutzungssituation Alle, Remote oder On Event; filtert den Fahrplan und bestimmt die Beginn-Meldungen.
_Avoid_: Filter, Ansicht, Präsenzmodus (gemeint ist On Event)

## Watchlist und Wiedergabe

**Liste**:
Eine benannte, selbst angelegte oder eingelesene Auswahl von Sessions; lässt sich einzeln teilen.
_Avoid_: Sammlung, Playlist, Ordner

**Standardliste**:
Die Liste, auf die ein Tipp auf den Stern eine Session legt; es gibt immer genau eine.
_Avoid_: Hauptliste, Favoriten

**Markierung**:
Dass eine Session auf mindestens einer Liste steht; Grundlage für Watchlist und Erinnerungen.
_Avoid_: Favorit, Bookmark, Merker

**Watchlist**:
Alle Sessions, die auf mindestens einer Liste stehen, jede nur einmal, automatisch in Bereiche gegliedert.
_Avoid_: Merkliste, Favoritenliste, Gesamtliste

**Bereich**:
Ein berechneter Abschnitt der Watchlist, zum Beispiel „Demnächst“ oder „Weiterschauen“.
_Avoid_: Kategorie, Tab, Ordner

**Aufzeichnung**:
Ein veröffentlichtes Video einer Session auf media.ccc.de, in einer oder mehreren Dateien je Sprache und Qualität.
_Avoid_: Recording, Video (für die Gesamtheit)

**Livestream**:
Die Live-Übertragung aus einem Raum während der Session.
_Avoid_: Stream (allein), Relive

**Fortschritt**:
Die zuletzt erreichte Wiedergabeposition einer Aufzeichnung, bezogen auf ihre Dauer.
_Avoid_: Resume-Punkt, Watch-Progress

**Gesehen**:
Zustand einer Session, deren Fortschritt einmal den Schwellwert erreicht hat oder der von Hand so markiert wurde.
_Avoid_: fertig, abgeschlossen

**Sicherung**:
Eine Datei mit allen Listen und dem gesamten Fortschritt, die auf ein anderes Gerät mitgenommen und dort eingelesen werden kann.
_Avoid_: Backup (in der Oberfläche), Export-Datei

**Weitester Stand**:
Beim Einlesen der Fortschritt, der weiter reicht: „gesehen“ vor jeder Position, sonst die größere Position.
_Avoid_: neuester Stand, Maximum

## Meldungen

**Vorwarnung**:
Die Meldung zur eingestellten Vorlaufzeit vor Beginn einer markierten Session.
_Avoid_: Reminder, Erinnerung (für diese Meldung allein)

**Startmeldung**:
Die zusätzliche Meldung genau zum Beginn einer markierten Session mit Livestream.
_Avoid_: Live-Benachrichtigung

**Änderungsmeldung**:
Die Meldung, dass sich Raum oder Zeit einer markierten Session geändert haben oder sie ausfällt.
_Avoid_: Update-Hinweis
