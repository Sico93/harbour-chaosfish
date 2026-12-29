---
status: angenommen; umgesetzt in 0.9.0
---

# ADR-010: Lokale Daten mit Export und Import

**Status:** Angenommen, umgesetzt in 0.9.0 (siehe „Umsetzung“). **Ergänzt durch ADR-015 (0.14.0):** neues Format Version 2 mit Listen; beim Fortschritt gilt statt „der neuere gewinnt“ eine Wahl, Standard „weitester Stand“.

## Kontext

Es gibt weder Login noch Synchronisation, die Daten sollen aber ein neues Gerät oder eine Neuinstallation überstehen.

## Entscheidung

Alle Daten liegen lokal in SQLite. Export und Import laufen über eine JSON-Datei.

```json
{
  "format": "c3media-backup",
  "version": 1,
  "exported_at": "2026-12-27T21:00:00Z",
  "talks": [
    {
      "guid": "00000000-0000-0000-0000-000000000000",
      "conference": "40c3",
      "title": "Beispieltalk",
      "marked_at": "2026-12-27T10:00:00Z",
      "position_ms": 1260000,
      "duration_ms": 3600000,
      "watched_at": null,
      "last_watched_at": "2026-12-27T20:30:00Z"
    }
  ],
  "settings": {
    "reminder_lead_min": 10,
    "watched_threshold": 97.5,
    "schedule_mode": "all",
    "audio_language": "original"
  }
}
```

## Vorschlag zur Umsetzung

- Der Import führt zusammen: Markierungen werden vereinigt, beim Fortschritt gewinnt der neuere `last_watched_at`, und „gesehen“ geht nie verloren.
- Einstellungen werden nur nach Rückfrage übernommen.
- Vor dem Import legt die App selbst eine Sicherung an.

## Umsetzung (0.9.0)

- **Format:** `"format": "chaosfish-backup"`, `"version": 1`, die Liste heißt `"sessions"` statt `"talks"` (Begriff aus dem Glossar). Felder je Session: `guid`, `title` (nur zur Orientierung), `marked_at` (null = nicht markiert), `position_ms`, `duration_ms`, `watched_at`, `last_watched_at`. Zeiten in ISO 8601 UTC. Andere Formate und neuere Versionen werden abgelehnt.
- **Ohne Einstellungen:** Gewünscht waren Watchlist und Fortschritt. Einstellungen fehlen in der Datei, damit entfällt die Rückfrage.
- **Zusammenführen** wie vorgeschlagen (`src/core/backup`, mit Tests): Markierungen werden vereinigt, das frühere `marked_at` bleibt. Beim Fortschritt gewinnt das neuere `last_watched_at`, bei Gleichstand der vorhandene Stand. Ein Vermerk „gesehen“ geht nie verloren, bei zwei Vermerken zählt der frühere.
- **Markierungen nur für Sessions im aktuellen Fahrplan.** Eine markierte guid ohne gespeicherten Stand würde sonst nach zwei Abrufen als „nicht mehr im Fahrplan“ gemeldet, ohne Titel (ADR-008). Der Fortschritt wird immer übernommen. Die Zahl der übersprungenen Markierungen zeigt die App an.
- **Alles oder nichts:** Der Import läuft in einer SQLite-Transaktion. Vorher schreibt die App den eigenen Stand nach `sicherung-vor-import.json` im App-Datenordner.
- **Ort:** `~/Documents/chaosfish-backup-JJJJ-MM-TT-HHMM.json`, Sailjail-Berechtigung `Documents` (in Harbour erlaubt). Eingelesen werden Dateien `chaosfish*.json` aus diesem Ordner, ohne Datei-Auswahl. Der Datenschutzhinweis steht in den Einstellungen über den Knöpfen.

## Folgen

Eine Synchronisation mit dem Hub bleibt möglich, ist aber nicht geplant. Die Datei verrät, welche Sessions jemand besucht oder ansieht. Beim Teilen sollte deshalb ein kurzer Hinweis erscheinen.
