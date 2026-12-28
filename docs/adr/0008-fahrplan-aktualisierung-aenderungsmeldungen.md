---
status: angenommen (Raum/Zeit geändert, Ausfall); Umsetzung vorgeschlagen
---

# ADR-008: Fahrplan-Aktualisierung und Änderungsmeldungen

**Status:** Angenommen sind Meldungen bei geändertem Raum oder geänderter Zeit und bei Ausfall, die Umsetzung ist ein Vorschlag.

## Kontext

Räume und Zeiten ändern sich während des Congress. Die Fahrplan-Seite nennt keine feste Aktualisierungsfrequenz.

## Entscheidung

Nach jedem Abruf vergleicht die App die markierten Sessions mit dem vorigen Stand und meldet Änderungen.

| Änderung | Meldung |
|---|---|
| Raum anders | „Neuer Raum: *alt* → *neu*“ |
| Beginn mindestens 5 min anders, oder `DELAYED` | „Neue Zeit: *alt* → *neu*“ |
| `CANCELED` | „Fällt aus: *Titel*“ |
| `DELETED`, oder `guid` fehlt in zwei Abrufen nacheinander | „Nicht mehr im Fahrplan: *Titel*“ |
| Titel, Beschreibung, Dauer | keine Meldung |

## Vorschlag zur Umsetzung

- Während der Veranstaltung wird alle 15 Minuten aktualisiert, davor alle 12 Stunden, danach nur auf Wunsch.
- Abgefragt wird bedingt, mit `If-None-Match` (ETag) und `If-Modified-Since`. **Geprüft am 27.12.2026:** Der Server liefert ein schwaches `ETag` und `Last-Modified` und antwortet auf beide Header mit `304`. Mit gzip umfasst ein vollständiger Abruf etwa 1,2 MB statt 4,3 MB. Selbst ohne `304` wären das bei 96 Abrufen am Tag höchstens rund 115 MB, mit `304` deutlich weniger.
- Einstellung „Nur im WLAN aktualisieren“.
- Fehlen plötzlich mehr als 20 % aller Sessions, gilt der Abruf als fehlerhaft und wird verworfen.
- Mehrere Änderungen an einer Session ergeben eine einzige Meldung. Zu vergangenen Sessions kommt keine Meldung.
- Nach einer Verschiebung wird die Erinnerung neu berechnet.

## Befund: Änderungen am 40C3 (27.12. 22:59 → 28.12. 08:11 UTC)

Vergleich zweier Schnappschüsse, Einzelheiten in [Versuche Dezember 2026](../versuche-2026-12.md):

- **`state` kommt weiterhin nirgends vor** (1421 von 1421 Sessions ohne `state`). Ausfälle und Verschiebungen sind nur am Vergleich zweier Abrufe erkennbar, nicht an einem Statusfeld.
- **Zeitänderungen:** 7 × Beginn, 9 × Ende. Die Spanne reicht von 15 Minuten (18:45 → 18:30) bis zu einem Tag (28.12. 14:45 → 29.12. 22:00). Manche Sessions haben nur ein neues Ende.
- **Raumänderungen:** 7. Zweimal bekam eine Session ohne Raum (`room: null`) erstmals einen Raum. Damit ändert sich auch ihr Aufzeichnungsstatus (ADR-003, Regel 6).
- **Weggefallen:** 8 guids ohne Nachfolger unter neuer guid. Sechs davon waren Dubletten: Derselbe Titel stand zweimal im Fahrplan, einmal mit `SELF_ORGANIZED`, einmal ohne, und beide verschwanden gemeinsam.
- **Neu:** 15 Sessions, alle SoS bzw. Assemblies.
- **Neu angelegt statt verschoben:** Eine SoS wurde im Hub neu angelegt. Die alte guid blieb erhalten, ihr Titel heißt jetzt `(moved event)`, und die Beschreibung verweist auf die neue Session. Den Zusammenhang gibt es nur als Text.
- Alle Änderungen betrafen SoS- und Assembly-Räume, keine Hauptsäle.
- `talks.next.guid` in `streams/v2.json` passte bei allen Hauptsälen zu einer guid im Fahrplan.

## Vorschlag aus dem Befund

- Eine **reine Änderung des Endes** wird vorerst **nicht** gemeldet (Nano, 28.12.2026). Für später vorgemerkt in `TODO.md`.
- „Raum erstmals angegeben“ (vorher `room: null`) wird wie eine Raumänderung gemeldet: „Raum: *neu*“.
- Ändert sich der Titel einer markierten Session in `(moved event)`, meldet die App „Neu angelegt: *alter Titel*“ und zeigt den Link aus der Beschreibung. Der Vergleich nutzt deshalb den zuletzt gemeldeten Titel aus `bookmark`, nicht den aktuellen.
- Dubletten (gleicher Titel, gleiche Zeit, gleicher Raum) werden im Fahrplan nicht zusammengefasst. Die Markierung bleibt an der guid hängen.

## Entscheidung 28.12.2026: Raumänderungen nur im Modus On Event

Nano: Raumänderungen werden nur im Modus On Event gemeldet, auch „Raum erstmals angegeben“. In Remote und Alle kommt dazu keine Meldung; ändert sich zugleich die Zeit, nennt die Meldung nur die Zeit. Der Vergleichsstand wird in jedem Modus fortgeschrieben, damit ein späterer Wechsel zu On Event keine veralteten Meldungen auslöst. Der Raum in der Vorwarnung (ADR-006) ist davon nicht betroffen.

## Umsetzung (0.4.0)

- `ChangeDetector::compare` (src/core/notices) vergleicht je markierter guid den gespeicherten Stand (`bookmark.seen_*`) mit dem neuen Fahrplan und liefert höchstens eine Meldung sowie den neuen Stand. Ohne Stand (markiert, bevor der Fahrplan da war) wird er still angelegt.
- „Nicht mehr im Fahrplan“ erst, wenn die guid in zwei Abrufen nacheinander fehlt (`bookmark.missing_count`, Schema 2) oder `DELETED` ist. Die Session bleibt in der Watchlist mit dem zuletzt bekannten Titel.
- Gegenprobe mit den Schnappschüssen 27.12. 22:59 → 28.12. 08:11 UTC, alle Sessions als markiert: 7 Meldungen in „Alle“ (die 7 Zeitänderungen), 12 in On Event (dazu 7 Raumänderungen, 2 Sessions mit beidem).
- Abruf alle 15 Minuten während der Veranstaltung, solange die App läuft; im Ruhezustand weckt `BackgroundJob` (Nemo.KeepAlive).
- Noch nicht: „Nur im WLAN aktualisieren“.
- Umsetzung 0.7.0: Der Parser liest bei `(moved event)` den Hub-Link `…/event/<slug>/` aus der Beschreibung, die App sucht die Session mit diesem Slug. Gefunden: Die Meldung nennt sie, Antippen öffnet sie. Gegenprobe 40C3 vom 28.12.: 1 von 1 gefunden.

## Offene Punkte

- `Last-Modified` lag beim ersten Abruf nur 44 Sekunden vor dem Abruf, und die Version trägt einen Zeitstempel. Vermutlich wird die Datei laufend neu erzeugt, sodass sich das ETag auch ohne inhaltliche Änderung ändert. Dann spart `304` nur selten etwas.
- Ob `state` in späteren Congress-Tagen doch noch auftaucht, zeigen weitere Schnappschüsse bis zum 30.12.2026.

## Folgen

In der Store-Variante kommen Änderungen nur an, solange die App läuft. Deshalb wird beim Öffnen immer aktualisiert.
