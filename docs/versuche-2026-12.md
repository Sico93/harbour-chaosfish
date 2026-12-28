# Versuche vor dem Bau (Stand 28.12.2026)

Das Protokoll gehört zu Abschnitt 11.3 des Entwurfs `c3media-app-entwurf.md`. Die Rohdaten liegen gzip-komprimiert unter `tests/data/`.

| Versuch | Stand | Ergebnis |
|---|---|---|
| Fahrplandaten | **erledigt** (Änderungen: 2 Schnappschüsse verglichen) | 16 % der Einträge haben den Status `UNKNOWN` (ohne Regel 6 wären es 39 %). Der Server unterstützt `ETag` und `If-Modified-Since` (Antwort `304`) |
| guid-Abgleich | **erledigt** | 179 von 180 Aufzeichnungen des 39C3 tragen eine Fahrplan-guid. Stichprobe: 19 von 20 gefunden, 1 noch nicht veröffentlicht |
| Tonspuren | **teilweise** | In HD gibt es eine eigene Datei pro Sprache, in SD nur eine Mehrspur-Datei. Offen ist, welche Spur QtMultimedia auf dem Gerät spielt |
| Livestream | offen | braucht das Jolla Phone, möglichst bis zum 30.12.2026 |
| Wecken | offen | braucht das Jolla Phone |

## Fahrplandaten (`schedule.v2.json`, 27.12.2026 22:59 UTC)

- Die Datei umfasst 4,33 MB, mit gzip übertragen 1,18 MB.
- Header: `etag: W/"…"`, `last-modified`. `If-None-Match` liefert `304`, ebenso `If-Modified-Since`.
- 1414 Events in einer flachen Liste `schedule.events[]` und 67 Räume.
- Aufzeichnung pro Raum: `<fehlt>` 25, `NOT_RECORDED_BY_DEFAULT` 17, `RECORDING_NOT_POSSIBLE` 16, `RECORD_BY_DEFAULT` 8, `RECORDING_FORBIDDEN` 1.
- Flags: `SELF_ORGANIZED` 297, `DO_NOT_RECORD` 146.
- `state` fehlt bei allen Events, `scheduling` bei allen Räumen.
- 329 Events haben `room: null`, davon 173 vom Typ OTHER und 156 vom Typ WORKSHOP.
- Status nach ADR-003 ohne Rang 1: `NO` 593, `YES` 265, `UNKNOWN` 556 (davon 329 ohne Raum).
- Räume haben `stream: {"id": "s1"}`. Das passt zu `stream: "s1"` in `streams/v2.json`, und auch die Raum-`guid` ist in beiden Dateien gleich.
- c3nav-Links gibt es bei 4 Räumen.

## streams/v2.json (gleicher Zeitpunkt)

- Liste von Veranstaltungen, darin `groups[].rooms[]` mit `guid`, `slug`, `schedulename`, `stream`, `link` und `talks.current`/`talks.next`.
- `talks.current.guid` ist vorhanden, nur bei Pausen nicht (`special: "pause"`).
- Streams je Raum: `hls-native`, `audio-native` und `hd-native`, alle mit `isTranslated: false`. Übersetzte Streams waren gerade nicht aktiv.

## voctoweb

- `GET /public/conferences/39c3`: 180 Events. `GET /public/conferences/40c3`: am 27.12. abends bereits 40 Events.
- Es gibt kein Lizenzfeld am Event.
- Event-Felder: `original_language`, `duration` (Sekunden), `recordings[]` mit `folder`, `mime_type`, `language`, `high_quality`, `width`, `size` (MB).

## Fahrplanänderungen (27.12. 22:59 → 28.12. 08:11 UTC)

| Art | Anzahl | Beispiele |
|---|---|---|
| Beginn geändert | 7 | 18:45 → 18:30; 10:30 → 08:00 mit Raumwechsel; 28.12. 14:45 → 29.12. 22:00 |
| Ende geändert | 9 | darunter zwei ohne Änderung des Beginns (01:25 → 01:55, 21:00 → 20:50) |
| Raum geändert | 7 | 2 × `null` → Raum; „SoS Shanghai“ → „SoS Lecture A1.b“; „B&B Workshop Room 1 + 2“ → „B&B Workshop Room 1“ |
| guid weggefallen | 8 | 3 Titelpaare als Dubletten (je einmal mit und ohne `SELF_ORGANIZED`), dazu 2 einzelne |
| guid neu | 15 | alles SoS bzw. Assemblies |
| `state` gesetzt | 0 | – |
| Titel geändert | 4 | darunter das Muster `(moved event)`: Die alte guid bleibt, die Beschreibung verlinkt die neu angelegte Session |

Keine Änderung betraf die Hauptsäle. `streams/v2.json` (08:11 UTC): `talks.next.guid` passte in allen Hauptsälen zu einer Fahrplan-guid. Übersetzte Streams waren nicht aktiv.

## Wiederholen

Für ADR-008 sind weitere Schnappschüsse von `schedule.v2.json` und `streams/v2.json` bis zum Ende des 40C3 (30.12.2026) nötig, damit echte Raum- und Zeitänderungen zum Testen vorliegen.
