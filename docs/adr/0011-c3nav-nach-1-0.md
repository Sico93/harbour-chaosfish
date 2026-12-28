---
status: angenommen (zurückgestellt)
---

# ADR-011: c3nav erst nach Version 1.0

**Status:** Angenommen, zurückgestellt.

## Kontext

Die Navigation zum Raum hilft vor allem im On-Event-Modus. Sie soll erst kommen, wenn alles andere läuft.

## Entscheidung

Bis 1.0 zeigt die App nur den Raumnamen. Die Links aus `rooms[].links` werden schon mitgespeichert, aber nicht angezeigt.

**Begonnen wird erst, wenn:**
1. alle Akzeptanzkriterien aus Abschnitt 11.2 des Entwurfs erfüllt sind und
2. die Erinnerungen eine ganze Veranstaltung lang zuverlässig funktioniert haben.

**Geplante Stufen:**
1. Knopf „Raum in c3nav öffnen“, der den mitgelieferten Link im Browser öffnet.
2. Zuordnung von Räumen ohne Link über die c3nav-API.
3. Route vom eigenen Standort, falls das ohne die Android-App sinnvoll machbar ist.

## Folgen

Stufe 1 ist wenig Aufwand, weil die Daten schon vorliegen. Nicht jeder Raum hat einen Link, dann bleibt es beim Namen. Am 27.12.2026 hatten nur 4 von 67 Räumen einen c3nav-Link.
