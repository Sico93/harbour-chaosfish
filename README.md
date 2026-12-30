# Chaosfish (harbour-chaosfish)

Fahrplan des Chaos Communication Congress für Sailfish OS, mit Livestreams und den Aufzeichnungen von media.ccc.de (Hintergründe in `c3media-app-entwurf.md` und `docs/adr/`).

**Funktionen:**

- Fahrplan (`schedule.v2.json`) mit Offline-Stand, Modus Alle/Remote/On Event, Tagesauswahl, Suche, Track-Farben und Filter nach Aufzeichnungsstatus
- Matrix-Ansicht aller Räume (vom Fahrplan nach links wischen)
- Mehrere Listen, die Watchlist zeigt sie zusammen; Listen lassen sich mit Fortschritt teilen und einlesen
- Erinnerungen und Meldungen bei geändertem Beginn, Absagen und (On Event) Raumwechseln
- Livestreams und Aufzeichnungen in HD in der App, mit Fortschritt, Weiterschauen, Steuerung auf dem Sperrbildschirm und Cover
- Downloads von Aufzeichnungen in HD, SD oder als Audio, zum Ansehen ohne Netz
- Liste der veröffentlichten Aufzeichnungen, sortiert nach Aufrufen oder Datum
- Beschreibung der Sessions, Teilen und Kopieren des Links
- Sicherung von Watchlist und Abspielstatus in den Ordner Dokumente
- Oberfläche auf Deutsch und Englisch, einstellbar; weitere Übersetzungen sind willkommen, siehe `CONTRIBUTING.md`

## Installieren mit Harpoon

[Harpoon](https://github.com/JuhaniLehtimaeki/Harpoon) installiert und aktualisiert Apps direkt aus den GitHub-Releases. In Harpoon die App mit der Adresse `https://github.com/Sico93/harbour-chaosfish` hinzufügen; Harpoon wählt das Paket für Gerät und Sailfish-Version. Ab 0.2.0 sind Releases reguläre Releases mit reiner Versionsnummer; bis 1.0 gilt die App insgesamt als Vorabversion. Die alten Testversionen `0.1.0-alpha.*` sind Prereleases.

## Installieren (Direktinstallation)

1. Unter *Actions* den letzten grünen Lauf öffnen und das passende Artefakt herunterladen:
   - Jolla Phone mit SFOS 5.2: `harbour-chaosfish-aarch64-sfos5.2.0.15`
   - andere aarch64-Geräte mit SFOS 5.1 oder neuer: `harbour-chaosfish-aarch64-sfos5.1.0.11`
   - ältere 32-Bit-Geräte: `harbour-chaosfish-armv7hl-sfos5.1.0.11`
2. Auf dem Telefon den Entwicklermodus aktivieren (Einstellungen → Entwicklerwerkzeuge), SSH und Passwort setzen.
3. RPM übertragen und installieren:

```sh
unzip harbour-chaosfish-aarch64-sfos5.2.0.15.zip
scp harbour-chaosfish-[0-9]*.aarch64.rpm defaultuser@<telefon-ip>:/home/defaultuser/
ssh defaultuser@<telefon-ip>
devel-su pkcon install-local harbour-chaosfish-[0-9]*.aarch64.rpm
```

Deinstallieren: `devel-su pkcon remove harbour-chaosfish`.

## Entwickeln

Siehe `CLAUDE.md` für Plattformgrenzen und Befehle. Die Kernlogik (`src/core/`) lässt sich mit Qt 5 auf jedem Rechner bauen und testen; die App nur im Sailfish SDK bzw. in CI.

## KI-Hinweis

Dieses Projekt wird überwiegend mit Claude Code (Anthropic) geschrieben und von einem Menschen geprüft.

## Lizenz

GPL-3.0-or-later, siehe `LICENSE`. Inhalte (Fahrplan, Aufzeichnungen) gehören den jeweiligen Rechteinhabern; die App lädt sie direkt von events.ccc.de und media.ccc.de.

Das App-Symbol steht unter CC BY-SA 4.0 und basiert auf „Voctocat“ von blinry (https://blinry.org/voctocat/), verändert. Details und Namensnennung: `icons/LICENSE.md`.
