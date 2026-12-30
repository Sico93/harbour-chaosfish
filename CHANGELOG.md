# Änderungen

Jeder Abschnitt heißt genau wie der Release-Tag; der Release-Workflow übernimmt ihn als Release-Notes.

## 1.2.0

Bis zum nächsten Event, kommt gut nach Hause und habt einen tollen Jahreswechsel! Für die Heimfahrt bringt Chaosfish nun eine Downloadfunktion mit!

- Downloads: Auf der Seite einer Session lädt „Herunterladen“ die Aufzeichnung aufs Telefon. Die Größe steht vorher auf dem Knopf. Heruntergeladene Aufzeichnungen spielen ohne Netz, auch mit Fortschritt und Weiterschauen
- Qualität unter Einstellungen → Aufzeichnungen und Livestreams: HD (Standard), SD oder nur Audio. Die Sprache folgt der Einstellung „Sprache“
- Neue Seite „Downloads“ im Menü des Fahrplans: laufende, wartende und fertige Downloads mit belegtem und freiem Speicher, Abspielen, Abbrechen und Löschen
- Es lädt immer nur ein Download, weitere warten. Am Ende kommt eine Meldung. Während des Downloads bleibt das Telefon wach, damit der Ruhezustand ihn nicht anhält
- Downloads liegen privat in Chaosfish und verschwinden beim Deinstallieren. Ein abgebrochener Download beginnt von vorn
- Achtung: Downloads laufen auch über mobile Daten

## 1.1.0

- Englisch: Die App gibt es jetzt auf Deutsch und Englisch. Unter Einstellungen → Ansicht → „Sprache der App“ wählst du Systemsprache, Deutsch oder English; der Wechsel gilt nach dem Neustart von Chaosfish. Ohne Einstellung folgt die App wie bisher der Sprache des Telefons, bei anderen Sprachen als Deutsch also jetzt Englisch
- Übersetzungen: Weitere Sprachen lassen sich per Pull Request beisteuern (`CONTRIBUTING.md`); eine neue Übersetzung erscheint automatisch in der Auswahl
- Die Einstellung für die Sprache von Aufzeichnungen und Livestreams steht jetzt im Abschnitt „Aufzeichnungen und Livestreams“

## 1.0.2

- Jolla Store: Das Release enthält zusätzlich `harbour-chaosfish-1.0.2-harbour.zip` mit den Paketen für den Store (Harbour verlangt ein Release-Feld nur aus Ziffern). Die Pakete und jeder Build sind mit Jollas Harbour-Validator geprüft
- Die App exportiert `main()`, wie Harbour es für den Schnellstart (Booster) verlangt
- In der App ändert sich sonst nichts

## 1.0.1

- „Jetzt“ sprang an den Listenanfang: Das Menü federte nach dem Sprung zurück an den Anfang. Jetzt springt die Liste erst, wenn das Menü zu ist
- Sprungmarke im Fahrplan: Über der Zeile, zu der „Jetzt“ springt, steht „Jetzt läuft …“, solange dort etwas läuft, sonst „Als Nächstes“. Die Marke erscheint nur während des Congress und nur am laufenden Tag
- Listen: „Umbenennen“ öffnet wieder den Namensdialog, und eine neue Standardliste ist sofort zu sehen, nicht erst nach einem Neustart. Ursache: Das Menü einer Zeile war noch nicht zu, als die Liste neu aufgebaut wurde. Das konnte die App auch abstürzen lassen. Dasselbe gilt jetzt auch für „Markierung entfernen“, „Von dieser Liste nehmen“ und „Abspielstatus zurücksetzen“ in der Watchlist

## 1.0.0

Erstes volles Release.

- Neues App-Symbol: die Voctocat mit Segelfisch auf der Sailfish-Blattform. Es basiert auf „Voctocat“ von blinry und steht unter CC BY-SA 4.0 (Namensnennung unter „Über Chaosfish“ und in `icons/LICENSE.md`). Der Code bleibt unter GPLv3
- Listen speichern: In der Ansicht einer Liste und im Menü unter „Listen“ schreibt „Speichern …“ die Liste in den Ordner Dokumente, ohne den Teilen-Dialog zu öffnen; wahlweise mit Fortschritt

## 0.14.0

- Mehrere Listen (ADR-015): Unter Watchlist → Listen eigene Listen anlegen, umbenennen, löschen und eine davon zur Standardliste machen. Die Watchlist zeigt alle Listen zusammen, jede Session nur einmal; Erinnerungen und Meldungen gelten für alles auf der Watchlist. Der Fortschritt gehört zur Session, nicht zur Liste
- Stern: Ein Tipp legt eine Session auf die Standardliste bzw. nimmt sie dort herunter. Steht sie noch auf anderen Listen, öffnet sich die Auswahl „Auf Listen“. Lange drücken auf den Stern oder „Auf Listen …“ im Menü wählt die Listen direkt. In der Ansicht einer einzelnen Liste nimmt „Von dieser Liste nehmen“ im Menü einer Zeile die Session genau von dieser Liste
- Listen teilen: Eine Liste wird als Datei im Ordner Dokumente gespeichert und über den Teilen-Dialog verschickt; vorher fragt die App, ob der Fortschritt mitgeht
- Einlesen von Listen und Sicherungen: Gibt es eine Liste schon, wählst du Zusammenführen, Ersetzen oder Als Kopie anlegen. Beim Fortschritt wählst du „Weitester Stand“ (Standard), „Alle aus der Datei“ oder einzeln je Session; „gesehen“ geht nie verloren. Sessions, die nicht im aktuellen Fahrplan stehen, kommen mit auf die Liste, ohne Meldungen
- Neues Dateiformat (Version 2) für Sicherung und Listen; ältere Sicherungen lassen sich weiter einlesen. Beim Update landen alle bisherigen Markierungen auf der Liste „Meine Watchlist“

## 0.13.0

- Neue Einstellung „Matrix im Querformat“ (Abschnitt „Ansicht“): Hochkant zeigt der Fahrplan die Liste, quer die Matrix; Drehen wechselt die Ansicht. Startet die App quer, öffnet sie gleich die Matrix. Ein Wisch zurück zur Liste bleibt möglich und schaltet nicht sofort wieder um
- Session-Details: Lange Titel und Untertitel brechen jetzt um, statt abgeschnitten zu werden

## 0.12.0

- Teilen: In den Details einer Session teilt das neue Symbol neben dem Stern den Link, über den Teilen-Dialog von Sailfish OS. Geteilt wird die Seite der Aufzeichnung auf media.ccc.de; solange es sie noch nicht gibt, der Eintrag im Fahrplan. Im Menü oben gibt es dazu „Teilen“ und „Link kopieren“

## 0.11.0

- Session-Details zeigen jetzt Kurzfassung und Beschreibung aus dem Fahrplan, in der Sprache des Telefons, sonst in der Sprache der Session oder auf Englisch. Formatierungen (Absätze, Listen, fett, kursiv) und Links werden dargestellt, Links öffnen im Browser

## 0.10.0

- Bedienung: Einstellungen und „Über Chaosfish“ liegen jetzt im Menü am unteren Ende des Fahrplans (nach oben schieben); oben bleiben Aktualisieren, Jetzt, Livestreams, Aufzeichnungen und Watchlist
- Matrix per Wisch: vom Fahrplan nach links wischen öffnet die Matrix, nach rechts wischen führt zurück. Der Menüeintrag „Matrix-Ansicht“ entfällt. Die Matrix wird nur gebaut, solange sie zu sehen ist

## 0.9.0

- Sicherung von Watchlist und Abspielstatus (Einstellungen, „Sichern“): erstellt eine Datei im Ordner Dokumente und liest sie auf einem anderen Gerät wieder ein. Beim Einlesen wird zusammengeführt: Markierungen kommen dazu, beim Abspielstatus gewinnt der neuere Stand, „gesehen“ geht nie verloren. Vorher legt die App eine eigene Sicherung an (ADR-010)
- Neue Berechtigung „Dokumente“ für die Sicherung; Sailfish OS fragt nach dem Update einmal danach
- Die Schwelle „Gilt als gesehen ab“ gilt jetzt auch für das erneute Ansehen und für das Ende beim ersten Ansehen; bisher blieb eine Aufzeichnung zwischen Schwelle und 97,5 % als angefangen stehen. Eine geänderte Schwelle ordnet die Listen sofort neu

## 0.8.0

- Neue Seite „Aufzeichnungen“ (Fahrplan, Menü oben): alle bisher veröffentlichten Aufzeichnungen der Veranstaltung, meistgesehen zuerst nach den Aufrufen auf media.ccc.de; im Menü umschaltbar auf „Neueste zuerst“. Zeilen mit Aufrufen, Fortschritt und Markierung wie in Fahrplan und Watchlist

## 0.7.0

- Erneutes Ansehen: Auch bei bereits gesehenen Aufzeichnungen merkt sich die App die Stelle wieder („Weiterschauen“, Balken), bis das Ende erneut erreicht ist
- „Abspielstatus zurücksetzen“ jetzt auch im Kontextmenü von Fahrplan und Watchlist

- Livestream startet nach der Spracheinstellung: Ist Deutsch oder Englisch gewählt und spricht die laufende Session eine andere Sprache, läuft gleich die Übersetzung, falls es eine gibt
- Sprache im Player wechseln, nur für diese Wiedergabe: live zwischen Original und Übersetzung, bei Aufzeichnungen Original/Deutsch/Englisch an derselben Stelle
- „(moved event)“: Die Meldung nennt die neu angelegte Session mit Zeit, Antippen öffnet sie; in den Details führt „Neu angelegt: zur neuen Session“ dorthin

## 0.6.0

- Watchlist nach Bereichen (ADR-004): Läuft jetzt, Demnächst, Weiterschauen, Bereit zum Ansehen, Wartet auf Aufzeichnung, Vorbei, Gesehen; ordnet sich mit der Uhr neu, mit Wochentag in jeder Zeile
- Cover: zeigt, was der Player spielt, mit Abspielen/Pause; sonst laufende und nächste markierte Sessions
- Sprache für Aufzeichnungen in den Einstellungen: Original, Deutsch oder Englisch (ADR-012); fehlt sie als eigene Datei, läuft das Original mit Hinweis

## 0.5.2

- „Jetzt“ sprang an den Tagesanfang, weil ganztägige Workshops (z. B. 10–22 Uhr) als laufend zählten. Jetzt zählen nur Sessions, die vor höchstens zwei Stunden begannen.

## 0.5.1

- Fortsetzen klappte nicht: Der Sprung kam, solange die Datei noch lud, und wurde ignoriert; danach überschrieb das Speichern die alte Stelle. Jetzt springt der Player erst bei laufender Wiedergabe, prüft nach und speichert erst, wenn er angekommen ist.

## 0.5.0

- Abspielfortschritt für Aufzeichnungen: Watchlist und Fahrplan zeigen einen Balken mit „noch 23 min“ bzw. „✓ Gesehen“
- „Weiterschauen“ setzt 5 Sekunden vor der letzten Stelle fort; gespeichert wird alle 10 Sekunden, bei Pause, Sprung und beim Verlassen, aber nur nach echtem Abspielen
- Ab 97,5 % gilt eine Aufzeichnung als gesehen (einstellbar 80–100 %); von Hand „Als gesehen markieren“ und „Fortschritt zurücksetzen“ in den Details
- Watchlist: Gesamtbalken über alle markierten Sessions mit Aufzeichnung („3 von 8 Aufzeichnungen gesehen · noch 2 h 10 min“), nach Laufzeit gewichtet
- Sperrbildschirm zeigt bei Aufzeichnungen die Position

## 0.4.1

- Aufzeichnungen: 45 Sekunden zurück und 30 Sekunden vor, im Player und auf dem Sperrbildschirm (dort über die Tasten „Vorheriger“ und „Nächster“)

## 0.4.0

- Erinnerungen an markierte Sessions: Vorwarnung vor Beginn (Standard 10 min, einstellbar 0–60), in den Modi Remote und Alle zusätzlich „Jetzt live“ zum Beginn, wenn der Raum einen Livestream hat. Antippen öffnet den Livestream bzw. die Details.
- Änderungsmeldungen für markierte Sessions: neue Zeit (ab 5 min), Ausfall, „(moved event)“, nicht mehr im Fahrplan. Raumänderungen nur im Modus On Event.
- Watchlist: Markierte Sessions, die aus dem Fahrplan verschwinden, bleiben mit „Nicht mehr im Fahrplan“ stehen.
- Während der Veranstaltung wird der Fahrplan alle 15 Minuten aktualisiert, solange die App läuft; im Ruhezustand des Telefons nur, wenn Sessions markiert sind (BackgroundJob).
- Neue Seite „Einstellungen“ (Pulley-Menü): Erinnerungen, Vorlaufzeit, Änderungsmeldungen
- Medienanzeige auf dem Sperrbildschirm (MPRIS): Titel, Sprecher und Raum, Abspielen und Pause; bei Aufzeichnungen auch Spulen
- Meldungen kommen nur, solange die App geöffnet oder minimiert ist (ADR-007).

## 0.3.0

- Laufende Sessions sind im Fahrplan und in der Watchlist hinterlegt und tragen „● Läuft“; hat ihr Raum einen Livestream, steht „● Läuft · Livestream“ da
- Livestream direkt aus der Session: lange drücken „Livestream ansehen“ oder Knopf in den Details, Wiedergabe in der App
- Matrix-Ansicht (Pulley-Menü): Räume als Spalten, Zeit nach unten, je Congress-Tag; Raumnamen und Uhrzeiten laufen beim Verschieben mit, eine Linie zeigt die aktuelle Uhrzeit. Antippen öffnet die Details, lange drücken markiert. Modus und Track-Filter gelten auch hier.
- Aufzeichnungen in der App abspielen: HD-MP4 in Originalsprache von media.ccc.de, mit Spulleiste; „Auf media.ccc.de öffnen“ bleibt als Ausweg
- Details-Seite aktualisiert sich selbst, wenn neue Daten ankommen (Markierung, Aufzeichnung)
- Noch nicht: Fortsetzen an der letzten Stelle (ADR-005), Wahl der Sprache

## 0.2.1

- Fahrplan: Tracks ein- und ausblenden (Knopf „Tracks“ unter der Tagesauswahl); die Auswahl bleibt nach einem Neustart erhalten. Die Watchlist zeigt markierte Sessions weiterhin aus allen Tracks.
- Neue Seite „Über Chaosfish“ (Pulley-Menü): Version, Lizenz, Quelltext, Stand der Daten und Quellen
- Livestreams: Abruf sofort beim Öffnen der Seite; Fehler stehen im Klartext auf der Seite und unter „Über“

## 0.2.0

- Sailjail-Berechtigung `Audio` für den Ton der Wiedergabe
- Neue Seite „Livestreams“ (Pulley-Menü im Fahrplan): alle Räume von streaming.media.ccc.de mit Vorschaubild, laufender Session, Fortschritt in Track-Farbe und nächster Session; wird jede Minute aktualisiert, solange die Seite offen ist
- Antippen spielt den Stream in HD in der App ab; lange drücken: nur Ton, Übersetzung (falls vorhanden), laufende Session markieren, im Browser öffnen
- Updates über Harpoon: Releases tragen nur noch die Versionsnummer (`0.2.0`), ohne Alpha-Zusatz. Von 0.1.0-alpha.x aus ist das ein normales Update.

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
