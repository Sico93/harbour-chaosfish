---
status: angenommen
---

# ADR-003: Aufzeichnungsstatus und Modusfilter

**Status:** Angenommen. Rang 6 wurde am 28.12.2026 aufgeteilt: Einträge ohne Raum gelten als `NO`.

## Kontext

Es gibt kein einzelnes Feld „wird aufgezeichnet“. Der Status ergibt sich aus Session und Raum und ist manchmal unbekannt.

## Entscheidung

Jede Session erhält einen berechneten Status `YES`, `NO` oder `UNKNOWN`. Unklare Sessions erscheinen in beiden Modi mit dem Hinweis „Aufzeichnung unklar“.

Es gilt die erste zutreffende Regel:

| Rang | Bedingung | Status |
|---|---|---|
| 1 | media.ccc.de liefert eine Aufzeichnung zur `guid` | `YES` |
| 2 | Session hat `DO_NOT_RECORD` (v1: `do_not_record: true`) | `NO` |
| 3 | Raum: `RECORDING_FORBIDDEN` oder `RECORDING_NOT_POSSIBLE` | `NO` |
| 4 | Raum: `NOT_RECORDED_BY_DEFAULT` | `NO` |
| 5 | Raum: `RECORD_BY_DEFAULT` | `YES` |
| 6 | Kein Raum (`room: null`) | `NO` |
| 7 | Raum: `UNKNOWN` oder Angabe fehlt | `UNKNOWN` |

| Modus | Zeigt |
|---|---|
| Remote | `YES` + `UNKNOWN` |
| On Event | `NO` + `UNKNOWN` |
| Alle (Standard) | alles |

## Vorschlag zur Umsetzung

- Der Modus wird über einen Umschalter oberhalb des Fahrplans gewählt und bleibt über einen Neustart hinweg erhalten.
- Er filtert den Fahrplan und legt Art und Inhalt der Beginn-Meldungen fest ([ADR-006](0006-beginn-benachrichtigung.md)). Die Watchlist zeigt in jedem Modus alle markierten Sessions, und für alle kommen Erinnerungen.
- Tag, Raum, Track und Suche lassen sich mit dem Modus kombinieren.

## Messung am 40C3-Fahrplan (27.12.2026, ohne Rang 1)

| Status | Anzahl | Anteil |
|---|---|---|
| `NO` | 593 | 42 % |
| `YES` | 265 | 19 % |
| `UNKNOWN`, Raum ohne `features` | 227 | 16 % |
| `UNKNOWN`, `room: null` | 329 | 23 % |

Von 67 Räumen haben 25 keine `features`-Angabe. `RECORD_BY_DEFAULT` gilt für access, distribute, fork, inspect, modify, c3lounge, Sendezentrum Bühne und CDC Square. Die in den Folgen vermutete Schwäche des Filters ist damit belegt: 39 % der Einträge erscheinen in beiden Modi.

**Entschieden am 28.12.2026:** Einträge mit `room: null` (SoS und Workshops) gelten als `NO`, denn ohne Raum gibt es weder Stream noch Aufzeichnung. Damit bleiben 227 Einträge (16 %) `UNKNOWN`.

## Ergänzung 28.12.2026: Unklare im Remote-Modus ausblendbar

Auf Wunsch von Nano gibt es im Modus Remote den Schalter „Unklare Aufzeichnungen ausblenden“. Standard ist aus, dann gilt die Tabelle oben. Eingeschaltet zeigt Remote nur `YES`. On Event und Alle bleiben unverändert. Die Einstellung bleibt nach einem Neustart erhalten.

## Ergänzung 28.12.2026: Tracks ausblenden

Im Fahrplan lassen sich einzelne Tracks ausblenden, auch „Ohne Track“. Der Filter wirkt zusätzlich zu Modus, Tag und Suche und wird gespeichert. Die Watchlist ignoriert ihn wie Modus und Tag: Was markiert ist, bleibt sichtbar.

## Folgen

- `YES` heißt „voraussichtlich“, nicht garantiert. Solange keine Aufzeichnung vorliegt, steht in der Oberfläche deshalb „wird voraussichtlich aufgezeichnet“.
- Im On-Event-Modus fehlen fast alle Sessions der Hauptsäle. Wer vor Ort auch dort zuhören will, braucht den Modus „Alle“.
