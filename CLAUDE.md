# harbour-chaosfish

Sailfish-OS-App: Fahrplan des Chaos Communication Congress, Watchlist, Erinnerungen und Wiedergabe von media.ccc.de. C++ (Qt 5) für Logik, QML/Silica für die Oberfläche. Lizenz GPLv3.

- Anforderungen und Hintergrund: `c3media-app-entwurf.md` (Teil B gilt vor Teil A)
- Entscheidungen: `docs/adr/` — vor Änderungen an Verhalten lesen, neue Entscheidungen dort festhalten
- Begriffe: `GLOSSARY.md` — diese Wörter in Code, UI-Texten und Doku verwenden; für die (englischen) UI-Texte gilt der Eintrag _English (UI)_
- Versuche und Messwerte: `docs/versuche-2026-12.md`

## Plattformgrenzen (hart)

- **Qt 5.6** auf dem Gerät. Lokal (Homebrew) und in CI-Tests läuft Qt 5.15: Was dort kompiliert, kann auf dem Gerät fehlen. Keine APIs nach Qt 5.6 (z. B. kein `QThread::create`, kein `QRandomGenerator`, kein `Qt::SkipEmptyParts`, kein `QString::chopped`).
- **QML**: nur Imports aus der Harbour-Allowlist (`sailfishos/sdk-harbour-rpmvalidator`, `allowed_qmlimports.conf`), `QtQuick 2.0`–`2.6`, `Sailfish.Silica 1.0`, `QtMultimedia 5.0`–`5.6`, `Nemo.KeepAlive 1.2`. Keine neue QML-Syntax: kein `required property`, kein `?.`/`??`, keine Inline-Komponenten. Eigene Properties nicht wie Item-Properties nennen (`state`, `data`, `children` …).
- **Harbour**: Binärname = Paketname = `harbour-chaosfish`; Dateien nur unter `/usr/bin/harbour-chaosfish`, `/usr/share/harbour-chaosfish`, `/usr/share/applications`, `/usr/share/icons/hicolor/*/apps`. Keine eigenen QML-Module außer mit URI `harbour.chaosfish`. Abhängigkeiten nur aus `allowed_requires.conf`.
- **Sailjail**: Berechtigungen in `harbour-chaosfish.desktop` unter `[X-Sailjail]`, Semikolon-getrennt. `OrganizationName`/`ApplicationName` dort und in `src/app/main.cpp` gleich halten, sie bestimmen `~/.local/share/<Org>/<App>`.
- **C++14**, kein Exceptions-basiertes Fehlerhandling in der Kernlogik.

## Aufbau

- `src/core/` — Logik ohne Oberfläche und ohne Netzwerk, nur `Qt5::Core`. Alles, was entscheidet (Status, Filter, Fortschritt, Änderungserkennung), gehört hierher und bekommt Tests in `tests/core/`.
- `src/data/` — Speicherung in SQLite (`Qt5::Sql`), ebenfalls ohne Oberfläche testbar (`tests/storage/`). Schema-Version über `PRAGMA user_version`, Migrationen in `BookmarkStore::migrate()`.
- `src/app/` — Netzwerk (`CachedDownload` für bedingte Abrufe mit Cache), Verdrahtung in `main.cpp`. Braucht `sailfishapp`, baut nur im Sailfish SDK.
- `qml/` — reine Ansicht. `pages/Notifier.qml` (Meldungen, BackgroundJob) wird per `Loader` geladen, damit ein Fehler mit Nemo-Modulen nicht die ganze App stoppt. `SessionDelegate.qml` ist die gemeinsame Zeile für Fahrplan und Watchlist. Seiten mit `property bool wantsLivestreams: true` lassen `streams/v2.json` jede Minute abfragen, solange sie vorn sind (`harbour-chaosfish.qml`).
- `tests/data/` — gzip-komprimierte Live-Schnappschüsse (40C3, 39C3, voctoweb). Rohdateien nicht unkomprimiert einchecken.

## Bauen und testen

```sh
# Kernlogik lokal (macOS, Homebrew qt@5)
cmake -S . -B build -DCHAOSFISH_BUILD_APP=OFF -DBUILD_TESTING=ON -DCMAKE_PREFIX_PATH=/opt/homebrew/opt/qt@5
cmake --build build -j && ctest --test-dir build --output-on-failure
```

Die App selbst baut nur im Sailfish SDK, hier über GitHub Actions (`.github/workflows/build.yml`). Auf Apple Silicon gibt es kein lokales SDK.

## Arbeitsweise

- **UI-Texte auf Englisch** in `qsTr()`/`QCoreApplication::translate()` (ADR-016). Danach `scripts/update-translations.sh` und die deutsche Übersetzung in `translations/harbour-chaosfish-de.ts` eintragen; die CI prüft beides. Kommentare und Doku bleiben Deutsch.
- Kleine, reviewbare Commits. KI-Anteil wird offen deklariert (README, Chum-Metadaten).
- Kein Code aus Chaos TV (marcohald/mediaCCC) übernehmen: keine Lizenz. FOSDEM Org (GPLv3) darf als Vorlage dienen.
- Keine echten Netzwerkzugriffe in Tests; Testdaten aus `tests/`.

## Release

1. `Version:` in `rpm/harbour-chaosfish.spec` setzen und einen Abschnitt `## <tag>` in `CHANGELOG.md` schreiben.
2. Tag pushen, z. B. `git tag 0.2.0 && git push origin 0.2.0`. Der Tag muss `Version:` entsprechen; jedes Release braucht eine neue Versionsnummer (ADR-014). Tags mit Zusatz (`0.3.0-rc.1`) gehen auch: Der Zusatz landet als `0.3.0~rc.1` in der RPM-Version.
3. `.github/workflows/release.yml` baut je SFOS-Version (`sfos5.1`, `sfos5.2`) und Architektur und veröffentlicht das GitHub-Release. Tags mit `-` werden Prereleases. Harpoon liest diese Releases. Dazu kommt `harbour-chaosfish-<tag>-harbour.zip` mit den Paketen für den Jolla Store (Release-Feld nur Ziffern); der Harbour-Validator (`.github/scripts/harbour-check.sh`) läuft in `build.yml` und für diese Pakete.
