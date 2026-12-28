---
status: angenommen; Umsetzung vorgeschlagen
---

# ADR-012: Tonspur einstellbar, Standard Originalsprache

**Status:** Angenommen, die Umsetzung ist ein Vorschlag.

## Kontext

Zu manchen Sessions gibt es Übersetzungen, als eigene Datei oder als zusätzliche Tonspur in derselben Datei. QtMultimedia auf dem Stand von Qt 5.6 bietet keine bequeme Auswahl der Tonspur.

## Entscheidung

Die bevorzugte Sprache ist eine zentrale Einstellung, standardmäßig die Originalsprache.

## Vorschlag zur Umsetzung

- Zur Auswahl stehen Original, Deutsch und Englisch. Im Player lässt sich die Sprache für eine einzelne Session wechseln.
- Aufzeichnung: Die App vergleicht `original_language` der Session mit `language` der Dateien und wählt die passende Datei. voctoweb verwendet dreistellige Codes nach ISO 639-2 (`deu`, `eng`, `spa`), die Einstellung dagegen `de` und `en`. Dafür braucht es eine Zuordnungstabelle.
- Livestream: `streams/v2.json` kennzeichnet übersetzte Streams mit `isTranslated`.
- Fehlt die gewünschte Sprache, läuft das Original, und die App weist kurz darauf hin.
- Der Fortschritt gilt pro Session, nicht pro Sprache.

## Befund 27.12.2026 (Beispiel-Session 39C3, `1511188c…`)

| folder | mime_type | language |
|---|---|---|
| h264-hd | video/mp4 | `deu`, `eng`, `spa` als **je eigene Datei** |
| h264-hd | video/mp4 | `deu-eng-spa` (Mehrspur) |
| h264-sd | video/mp4 | nur `deu-eng-spa` (Mehrspur) |
| webm-hd, webm-sd, av1-hd | video/webm | nur Mehrspur |
| mp3 / mp3-translated, opus / opus-translation | audio | je Sprache |

In HD lässt sich die Sprache damit Harbour-konform wählen, ohne eigene GStreamer-Pipeline. SD gibt es nur als Mehrspur-Datei. **Entschieden am 28.12.2026:** Die App spielt immer die HD-Datei in der Wunschsprache, auch bei mobilen Daten ([ADR-009](0009-vom-livestream-zur-aufzeichnung.md)). Ob und welche Spur QtMultimedia aus einer Mehrspur-Datei abspielt, zeigt der Versuch „Tonspuren“ auf dem Jolla Phone.

## Umsetzung (0.6.0)

Einstellung Original/Deutsch/Englisch (`recording_language`, ISO 639-2). Es zählt nur eine eigene Datei in der Sprache; eine Mehrspur-Datei nicht, weil QtMultimedia die Tonspur nicht wählen kann. Sonst läuft das Original, und der Player zeigt einen Hinweis. **0.7.0:** Wechsel pro Wiedergabe im Player. Livestreams: Die Übersetzung startet, wenn eine Wunschsprache gesetzt ist, die laufende Session eine Sprache angibt und die Wunschsprache nicht darunter ist (zweisprachige Sessions laufen im Original).

## Folgen

Bei Sessions, deren Übersetzung nur als zweite Tonspur vorliegt, kann die App sie eventuell nicht abspielen.
