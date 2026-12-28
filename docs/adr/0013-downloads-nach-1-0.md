---
status: angenommen (zurückgestellt)
---

# ADR-013: Downloads erst nach Version 1.0

**Status:** Angenommen, zurückgestellt.

## Kontext

Offline-Ansehen ist gewünscht, für die erste Version aber nicht nötig. Downloads brauchen eine Speicherverwaltung, ein Fortsetzen nach Abbruch und einen Umgang mit den Lizenzen der Sessions.

## Entscheidung

Version 1.0 spielt nur per Stream ab. Downloads folgen danach.

## Vorschlag zur Umsetzung

- Der Player bekommt seine Adresse schon jetzt über eine eigene Klasse `MediaSource`. Später liefert sie bei vorhandenem Download den lokalen Pfad.
- Der Fortschritt hängt an der `guid` und gilt damit für Stream und Datei gleichermaßen.
- Vor dem Bau zu klären: Lizenzangabe pro Session, Speicherort, Löschen nach „Gesehen“, Download nur im WLAN.

**Befund 27.12.2026:** Die Events der voctoweb-API enthalten **kein Lizenzfeld**. Eine Lizenzangabe pro Session müsste aus einer anderen Quelle kommen, oder es bleibt beim allgemeinen Hinweis von media.ccc.de.

## Folgen

Der spätere Einbau berührt weder Watchlist noch Fortschritt.
