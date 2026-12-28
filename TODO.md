# Später

Ideen und Wünsche, die bewusst nicht in die aktuelle Stufe gehören. Die Stufen stehen in `c3media-app-entwurf.md`, Abschnitt 11.1.

- [ ] **Änderung nur am Ende einer Session melden** (≥ 5 min), wenn der Beginn gleich bleibt. Kam am 40C3 vor, ist vorerst nicht wichtig (Nano, 28.12.2026). Siehe [ADR-008](docs/adr/0008-fahrplan-aktualisierung-aenderungsmeldungen.md).
- [ ] **Benachrichtigungen bei Änderungen an markierten Sessions**: neuer Raum, neue Zeit, Ausfall, `(moved event)`. Ist für Stufe 0.3 geplant (ADR-008), baut auf Markieren (0.1) und Erinnerungen auf.
- [ ] **Markierte Sessions, die aus dem Fahrplan verschwinden**, weiter in der Watchlist zeigen (mit gespeichertem Titel aus `bookmark.seen_title`) und als „Nicht mehr im Fahrplan“ kennzeichnen. Die Daten werden seit 0.1.0-alpha.2 beim Markieren gespeichert; Anzeige und Meldung kommen mit den Änderungsmeldungen (ADR-008).
- [ ] **Fortsetzen an der letzten Stelle** für Aufzeichnungen (ADR-005): Position je guid in SQLite speichern, beim Öffnen anbieten; „gesehen“ ab 97,5 %.
- [ ] **Sprache für Aufzeichnungen wählen** (ADR-012): Einstellung Original/Deutsch/Englisch, `EventRecordings::videoUrl(language)` ist vorbereitet.
- [ ] Matrix: Leistung auf dem Gerät prüfen (bis 65 Räume und 390 Sessions pro Tag); notfalls Blöcke nur im sichtbaren Bereich erzeugen.
