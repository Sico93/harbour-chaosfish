---
status: angenommen; Format vorgeschlagen
---

# ADR-010: Lokale Daten mit Export und Import

**Status:** Angenommen, das Format ist ein Vorschlag.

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

## Folgen

Eine Synchronisation mit dem Hub bleibt möglich, ist aber nicht geplant. Die Datei verrät, welche Sessions jemand besucht oder ansieht. Beim Teilen sollte deshalb ein kurzer Hinweis erscheinen.
