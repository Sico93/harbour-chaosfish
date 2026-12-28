# Änderungen

Jeder Abschnitt heißt genau wie der Release-Tag; der Release-Workflow übernimmt ihn als Release-Notes.

## 0.2.0-alpha.1

- Sailjail-Berechtigung `Audio` für den Ton der Wiedergabe
- Neue Seite „Livestreams“ (Pulley-Menü im Fahrplan): alle Räume von streaming.media.ccc.de mit Vorschaubild, laufender Session, Fortschritt in Track-Farbe und nächster Session; wird jede Minute aktualisiert, solange die Seite offen ist
- Antippen spielt den Stream in HD in der App ab; lange drücken: nur Ton, Übersetzung (falls vorhanden), laufende Session markieren, im Browser öffnen
- Updates über Harpoon: Der Prerelease-Zusatz steht jetzt in der Paketversion (`0.2.0~alpha.1`), damit Harpoon neue Alphas als Update erkennt. Von 0.1.0-alpha.x aus ist das ein normales Update.

## 0.1.0-alpha.2

- Sessions markieren: lange drücken oder Stern in den Details; Watchlist über das Pulley-Menü
- Markierungen werden in einer SQLite-Datenbank gespeichert und überstehen einen Neustart
- Farbiger Balken je Track, Track-Name in der Liste
- Auswahl des Congress-Tags (06:00 bis 06:00), Suche nach Titel, Person, Raum und Track
- Beim Start und mit „Jetzt“ springt die Liste zur aktuellen Uhrzeit
- Remote-Modus: Schalter, um Sessions mit unklarer Aufzeichnung auszublenden
- Veröffentlichte Aufzeichnungen sind mit „▶ media.ccc.de“ gekennzeichnet und verlinkt
- Noch nicht enthalten: Wiedergabe in der App, Erinnerungen

## 0.1.0-alpha.1

Erster Testbuild, noch nicht für den Alltag gedacht.

- Fahrplan des 40C3 laden und offline aus dem gespeicherten Stand zeigen
- Modus Alle, Remote und On Event: filtert nach Aufzeichnungsstatus
- Session-Details mit Raum, Zeit und Aufzeichnungsstatus
- Noch nicht enthalten: Markieren, Watchlist, Erinnerungen, Wiedergabe
