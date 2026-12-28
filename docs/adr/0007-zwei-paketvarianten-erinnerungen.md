---
status: angenommen (zwei Varianten); technische Wahl vorgeschlagen
---

# ADR-007: Zwei Paketvarianten für Erinnerungen

**Status:** Angenommen sind die zwei Varianten, die technische Wahl ist ein Vorschlag.

## Kontext

`BackgroundJob` hält eine laufende App wach, startet aber keine beendete. Aus Java-Sicht entspricht das `@Scheduled`: Es läuft nur, solange die Anwendung läuft. Der Harbour-Validator lehnt Dateien außerhalb der erlaubten Paketpfade ab, und dazu gehört vermutlich auch eine systemd-Unit.

## Entscheidung

Eine Codebasis, zwei Pakete.

| | Jolla Store | OpenRepos/Chum |
|---|---|---|
| Erinnerung bei laufender oder minimierter App | ja | ja |
| Erinnerung bei beendeter App | **nein** | ja, über Hintergrunddienst |
| Technik | `Nemo.KeepAlive` `BackgroundJob` | kleiner Dienst als systemd-User-Unit |
| Harbour-Validator | muss bestehen | nicht maßgeblich |

## Vorschlag zur Umsetzung

- Eine gemeinsame Klasse `ReminderEngine` berechnet, was wann fällig ist. Nur das Wecken unterscheidet sich zwischen den Varianten.
- Welche Variante entsteht, entscheidet beim Bauen eine RPM-Option, zum Beispiel `--with daemon`.
- Der Dienst hat keine Oberfläche, liest dieselbe Datenbank und wartet mit `libkeepalive` auf die nächste fällige Erinnerung. Das entspricht der Aufteilung in Daemon und UI bei harbour-amazfish.
- Ist der Dienst aktiv, meldet nur er, sonst käme jede Meldung doppelt.
- Die Store-Version sagt in den Einstellungen deutlich: „Erinnerungen kommen nur, solange die App geöffnet oder minimiert ist.“

## Folgen

- Die Startmeldung soll möglichst auf die Minute genau kommen. Vorschlag: Das Gerät wird schon bei der Vorwarnung oder kurz vor Beginn geweckt, und ein normaler Timer überbrückt die letzten Sekunden bis zum Start.
- `BackgroundJob` garantiert keine genaue Zeit. Mit `minimumWait`/`maximumWait` wird ein Fenster kurz vor dem Termin gewählt. Abweichungen von wenigen Minuten sind möglich und müssen auf dem Gerät gemessen werden.
- Die App in der Sandbox und der Dienst außerhalb müssen dieselbe Datenbank erreichen. Das ist der wichtigste technische Test, bevor der Dienst gebaut wird.
- SQLite läuft im WAL-Modus, damit App und Dienst gleichzeitig zugreifen können.
