---
status: angenommen, umgesetzt in 1.2.0
---

# ADR-013: Downloads erst nach Version 1.0

**Status:** Angenommen, umgesetzt in 1.2.0 (31.12.2026).

## Kontext

Offline-Ansehen ist gewünscht, für die erste Version aber nicht nötig. Downloads brauchen eine Speicherverwaltung, ein Fortsetzen nach Abbruch und einen Umgang mit den Lizenzen der Sessions.

## Entscheidung

Version 1.0 spielt nur per Stream ab. Downloads folgen danach.

## Vorschlag zur Umsetzung

- Der Player bekommt seine Adresse schon jetzt über eine eigene Klasse `MediaSource`. Später liefert sie bei vorhandenem Download den lokalen Pfad.
- Der Fortschritt hängt an der `guid` und gilt damit für Stream und Datei gleichermaßen.
- Vor dem Bau zu klären: Lizenzangabe pro Session, Speicherort, Löschen nach „Gesehen“, Download nur im WLAN.

**Befund 27.12.2026:** Die Events der voctoweb-API enthalten **kein Lizenzfeld**. Eine Lizenzangabe pro Session müsste aus einer anderen Quelle kommen, oder es bleibt beim allgemeinen Hinweis von media.ccc.de.

## Umsetzung in 1.2.0 (31.12.2026)

Entscheidungen des Nutzers vor dem Bau:

- **Speicherort privat in der App** (`~/.local/share/io.github.sico93/harbour-chaosfish/downloads`): keine neue Sailjail-Berechtigung. Downloads sind nur in Chaosfish sichtbar und verschwinden beim Deinstallieren. Den Ordner Videos (Berechtigung `Videos`) haben wir verworfen.
- **Qualität einstellbar:** HD (Standard), SD oder nur Audio. Die Sprache folgt der Einstellung für Aufzeichnungen (ADR-012).
  - HD wählt wie beim Streamen.
  - SD gibt es bei media.ccc.de meist nur als Mehrspur, dann läuft das Original.
  - Audio nimmt MP3 (Opus nur ersatzweise), weil GStreamer MP3 sicher abspielt. Die Übersetzung liegt dort als eigene Datei vor.
  - Fehlt eine Stufe, nimmt die App die nächstbessere.
- **Keine WLAN-Sperre:** Ein Download startet nur auf Antippen, und die Größe steht vorher auf dem Knopf.

Technik (`src/app/downloadservice`, Auswahl in `EventRecordings::downloadRecording`):

- Es läuft immer nur ein Download, weitere warten. Die Daten gehen direkt in `<guid>.part`, die Datei wird erst nach vollständigem Empfang umbenannt.
- Weiterleitungen löst die App selbst auf, weil Qt 5.6 keinem Wechsel von https auf http folgt.
- Nach 60 s ohne Daten bricht der Download ab. Vor dem Start muss die Größe plus 200 MB Reserve frei sein.
- `index.json` merkt sich Titel, Qualität und Sprache. Beim Start werden Teildateien und Dateien ohne Eintrag gelöscht.
- `KeepAlive` hält das Gerät wach, solange ein Download läuft. Am Ende kommt eine Meldung.
- Der Player spielt eine vorhandene Datei ohne Netz ab, der Fortschritt hängt weiter an der guid. Einen Sprachwechsel gibt es dabei nicht, weil die Datei nur eine Sprache hat.
- `MediaSource` aus dem Vorschlag oben war nicht nötig: Der Player fragt `downloadService.localUrl()`.

Bewusst offen:

- Fortsetzen nach Abbruch (Range), denn ein abgebrochener Download beginnt von vorn
- Automatisches Löschen nach „Gesehen“
- WLAN-Erkennung
- Lizenzangabe pro Session (siehe Befund)

## Folgen

Der spätere Einbau berührt weder Watchlist noch Fortschritt.
