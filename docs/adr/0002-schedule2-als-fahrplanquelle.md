---
status: angenommen (Umfang, Erweiterbarkeit); Umsetzung vorgeschlagen
---

# ADR-002: Schedule2 als Fahrplanquelle, Veranstaltungen per Konfiguration

**Status:** Angenommen sind Umfang und Erweiterbarkeit, die Umsetzung ist ein Vorschlag.

## Kontext

Gezeigt werden soll der gesamte Fahrplan mit Assemblies und SoS. Den enthält nur die zusammengeführte Datei `schedule.v2.json`, während `fahrplan.v2.json` nur die Hauptsäle abdeckt. Die URLs ändern sich von Jahr zu Jahr.

## Entscheidung

Hauptquelle ist `schedule.v2.json`. Zunächst wird nur der Congress unterstützt, aber jede Veranstaltung ist ein Konfigurationseintrag statt fester Code.

## Vorschlag zur Umsetzung

```json
{
  "id": "40c3",
  "title": "40C3",
  "timezone": "Europe/Berlin",
  "schedule_v2": "https://fahrplan.events.ccc.de/congress/2026/schedules/schedule.v2.json",
  "schedule_v1": "https://fahrplan.events.ccc.de/congress/2026/schedules/schedule.json",
  "voctoweb_acronym": "40c3",
  "streaming_slug": "40c3",
  "c3nav_base": "https://40c3.c3nav.de"
}
```

- Für jedes Format gibt es einen eigenen Parser, alle füllen dasselbe interne Modell. Scheitert v2, greift v1.
- Unbekannte Felder, Flags und Statuswerte werden ignoriert und nicht als Fehler behandelt.
- Der Schlüssel für alles ist die Session-`guid`.

## Aufbau der Live-Daten (gemessen am 27.12.2026)

Die Datei hat eine andere Struktur als das klassische Format. Einzelheiten stehen in [Versuche Dezember 2026](../versuche-2026-12.md).

- `schedule.events[]` ist eine flache Liste mit 1414 Einträgen und nicht nach Tag und Raum geschachtelt wie in v1. `start` und `end` sind ISO-Zeitstempel mit Offset.
- `event.room` ist ein Objekt `{name, slug, guid}` oder `null`. Das betrifft 329 Einträge, alle SoS oder Workshops.
- `conference.timeZone` ist ein Objekt `{name: "Europe/Berlin"}`.
- Typen: `OTHER` 578, `WORKSHOP` 531, `TALK` 291, `CONCERT` 10, `CEREMONY` 2, `PERFORMANCE` 2.
- `state` (Schema) und `scheduling: CONCURRENT` (Schema) kommen in den Live-Daten **noch nicht vor**. Der Parser behandelt beide als optional.

## Folgen

- Ein Abruf umfasst rund 4,3 MB, mit gzip etwa 1,2 MB. Geparst wird in einem Worker-Thread, das Ergebnis landet in SQLite. Beim Start zeigt die App den gespeicherten Stand, also auch offline.
- Schedule2 ist noch Beta. Beispieldateien liegen unter `tests/data/40c3/`.
- Laut Schema können in einem Raum mehrere Sessions gleichzeitig laufen. Die Ansicht muss deshalb Überlappungen im selben Raum darstellen können.
