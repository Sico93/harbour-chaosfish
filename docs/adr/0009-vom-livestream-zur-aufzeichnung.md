---
status: angenommen (Wiedergabe aus der Watchlist); Umsetzung vorgeschlagen
---

# ADR-009: Vom Livestream zur Aufzeichnung

**Status:** Angenommen ist die Wiedergabe aus der Watchlist, die Umsetzung ist ein Vorschlag.

## Kontext

Aufzeichnungen erscheinen mit Verzögerung. Eine Meldung dafür ist nicht gewünscht, der Stand soll aber in der Liste sichtbar sein.

## Entscheidung

Für beendete markierte Sessions fragt die App `https://api.media.ccc.de/public/events/<guid>` ab. Liegt ein Video vor, wandert die Session ohne Meldung nach „Bereit zum Ansehen“.

## Vorschlag zur Umsetzung

- Abgefragt wird beim Öffnen der Watchlist und danach höchstens alle 30 Minuten. Sessions mit Status `NO` werden nur einmal täglich geprüft.
- Bevorzugt wird H.264/MP4 in HD, auch bei mobilen Daten (entschieden am 28.12.2026), weil nur HD eine eigene Datei pro Sprache hat. Die Tonspur regelt [ADR-012](0012-tonspur-originalsprache.md).
- Erst wenn die Suche über die guid scheitert, wird über Slug oder Titel gesucht, und den Treffer bestätigt der Nutzer.
- Relive, also das Ansehen vor der Veröffentlichung, kommt später. Der Endpunkt ist noch nicht geprüft.

## Befund 27.12.2026

Die guid-Verknüpfung ist bestätigt. 179 der 180 Aufzeichnungen des 39C3 auf media.ccc.de tragen eine guid aus dem 39C3-Fahrplan. Bei einer Stichprobe von 20 Sessions aus aufgezeichneten Sälen fanden 19 ihre Aufzeichnung; der 20. ist (noch) nicht veröffentlicht und liefert `404`. Vom 40C3 waren am ersten Tag abends schon 40 Aufzeichnungen veröffentlicht.

## Umsetzung (0.1.0-alpha.2)

Als ersten Schritt liest die App `GET /public/conferences/<acronym>` (eine Abfrage für die ganze Veranstaltung, rund 150 KB, bedingt mit ETag) statt einer Abfrage pro Session. Jede Session, deren guid dort vorkommt, ist `YES` (Regel 1) und verlinkt über `frontend_link` auf ihre Seite bei media.ccc.de. Abgespielt wird vorerst im Browser; der eigene Player folgt mit Stufe 0.2.

## Livestreams (0.2.0-alpha.1)

Die Seite „Livestreams“ liest `streams/v2.json` und zeigt je Raum die laufende und die nächste Session. Abgespielt wird das größte Video in Originalsprache (`isTranslated: false`), entsprechend „immer HD“ und [ADR-012](0012-tonspur-originalsprache.md); Übersetzung und Ton allein stehen im Kontextmenü. Die Datei wird nur abgefragt, solange die Seite oder der Player vorn ist und die App im Vordergrund läuft, dann jede Minute. Am 28.12.2026 hatte kein 40C3-Raum einen übersetzten Stream.

## Wiedergabe in der App (0.3.0)

„Aufzeichnung abspielen“ fragt `GET /public/events/<guid>` ab und spielt die gewählte Datei im eigenen Player (QtMultimedia). Gewählt wird nach [ADR-012](0012-tonspur-originalsprache.md): `h264-hd` als eigene Datei in der Originalsprache, sonst HD-Mehrspur, sonst SD, sonst irgendein MP4 (`EventRecordings::videoUrl`). WebM kommt nur, wenn es kein MP4 gibt. Liefert die Abfrage `404`, meldet der Player „Noch keine Aufzeichnung veröffentlicht“. Fortschritt und Fortsetzen ([ADR-005](0005-fortschritt-und-gesehen.md)) fehlen noch.

Aus einer laufenden Session führt „Livestream ansehen“ in den Stream ihres Raums. Fahrplan und `streams/v2.json` teilen die Raum-guid (geprüft am 28.12.2026: 8 von 10 Stream-Räumen stehen im Fahrplan, `chaos-mauldasch` und `infobeamer` nicht).

## Folgen

Den Stand zeigt ein Zähler am Bereich „Bereit zum Ansehen“ statt einer Meldung. Player und Fortschritt arbeiten nur mit der `guid` und wissen nichts vom Fahrplan.
