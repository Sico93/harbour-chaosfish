# Später

Ideen und Wünsche, die bewusst nicht in die aktuelle Stufe gehören. Die Stufen stehen in `c3media-app-entwurf.md`, Abschnitt 11.1.

- [ ] **Änderung nur am Ende einer Session melden** (≥ 5 min), wenn der Beginn gleich bleibt. Kam am 40C3 vor, ist vorerst nicht wichtig (Nano, 28.12.2026). Siehe [ADR-008](docs/adr/0008-fahrplan-aktualisierung-aenderungsmeldungen.md).
- [ ] **Fortsetzen an der letzten Stelle** für Aufzeichnungen (ADR-005): Position je guid in SQLite speichern, beim Öffnen anbieten; „gesehen“ ab 97,5 %.
- [ ] **Sprache für Aufzeichnungen wählen** (ADR-012): Einstellung Original/Deutsch/Englisch, `EventRecordings::videoUrl(language)` ist vorbereitet.
- [ ] Matrix: Leistung auf dem Gerät prüfen (bis 65 Räume und 390 Sessions pro Tag); notfalls Blöcke nur im sichtbaren Bereich erzeugen.
- [ ] **Änderungsmeldungen**: „Nur im WLAN aktualisieren“; bei `(moved event)` den Link aus der Beschreibung anbieten (ADR-008).
- [ ] **Antippen einer Meldung bei beendeter App**: braucht einen eigenen D-Bus-Dienst bzw. die Variante mit Hintergrunddienst (ADR-007).
