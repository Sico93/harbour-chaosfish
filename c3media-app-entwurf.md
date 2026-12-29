# media.ccc.de + Fahrplan auf SailfishOS: Bestandsaufnahme, Funktionsabgleich und Entwicklungsgrundlage (Stand 27.12.2026, 40C3)

> **Aufbau:** Teil A (Abschnitte 1–7) ist der Recherchebericht. Teil B ab Abschnitt 8 enthält Anforderungen und ADRs. Wo sich beide widersprechen, gilt Teil B; die Korrekturen stehen in Abschnitt 8.4.

Eine native SailfishOS-App, die media.ccc.de-Videos abspielt **und** gleichzeitig den Fahrplan zeigt, gibt es nach dieser Recherche nicht. Heute sofort nutzbar ist **SailPipe** (NewPipe-Extractor-Client, OpenRepos, nur aarch64) für Videos plus eine separate Fahrplan-Lösung (Browser/PWA oder die Android-App „40C3 Schedule“ unter AppSupport). Merkliste und Watch-Fortschritt fehlen in allen geprüften nativen Apps. Empfohlen wird ein **schlanker Neubau** als native Silica-App direkt gegen die voctoweb-API und den Congress-Fahrplan, mit FOSDEM Org (GPLv3) als Referenz für den Fahrplan-Teil – gehostet auf GitHub/GitLab, nicht auf Codeberg, falls überwiegend mit Claude Code geschrieben wird.

## TL;DR

- **Sofort nutzbar:** SailPipe (https://openrepos.net/content/flypig/sailpipe) spielt media.ccc.de-Inhalte nativ ab; den 40C3-Fahrplan gibt es parallel über fahrplan.events.ccc.de im Browser, eine PWA (z. B. Skedz) oder „40C3 Schedule“ (EventFahrplan) unter Android AppSupport. Eine Merkliste mit Fortschritt bietet keine native App; am nächsten kommt die Android-Kombination EventFahrplan → Chaosflix (Favoriten als Bookmarks), deren Lauffähigkeit unter AppSupport nicht geprüft ist und deren Player-App veraltet ist.
- **Upstream-Erweiterung ist unattraktiv:** SailPipe hängt an einer per GraalVM nativ kompilierten Java-Bibliothek, ist nur für aarch64 verfügbar, fällt durch die Harbour-Validierung und liegt auf Codeberg, dessen Nutzungsbedingungen seit Juli 2026 überwiegend KI-generierte Projekte verbieten. Kein geprüftes Projekt hat eine explizite KI-Beitragsregel – das ist **keine** Erlaubnis; Maintainer vorher fragen.
- **Empfehlung:** Neubau „harbour-c3media“ (Arbeitstitel) in QML/C++ mit QtMultimedia, SQLite und Nemo.KeepAlive – alles auf der Harbour-Allowlist; Verknüpfung Fahrplan ↔ Aufzeichnung über die Event-**guid**; MVP = Browser + Player + Merkliste + Resume, danach Split-View mit Live-Fahrplan, Livestreams und Schedule2.

---

# Teil A – Recherche

## 1. Fazit für Eilige

| Frage | Antwort |
|---|---|
| Welche App sofort? | **SailPipe** (Videos, Suche, Download) + Fahrplan im Browser bzw. „40C3 Schedule“ unter AppSupport |
| Was fehlt? | Gleichzeitige Fahrplan-Ansicht, Merkliste, Watch-Fortschritt pro Talk, Fortschrittsanzeige in einer Liste |
| Weg? | Neubau (native Silica-App), Fahrplan-Code von FOSDEM Org als Referenz, Datenmodell-Ideen von „Chaos TV“ (marcohald/mediaCCC) und SailVideo |
| KI-Commits? | Codeberg: überwiegend KI-generierte Projekte verboten. GitHub: keine Plattformbeschränkung. Chum: freiwillige KI-Kennzeichnung geplant. Projekte selbst: keine Aussage gefunden |

---

## 2. Bestandsaufnahme

### 2.1 Wo gesucht wurde

Jolla Store/Harbour (indirekt über Forum, FOSDEM-App-Liste und Entwicklerblogs, da der Store keine Web-Oberfläche hat), OpenRepos, SailfishOS:Chum (sailfishos-chum.github.io), forum.sailfishos.org, GitHub, GitLab, Codeberg, c3voc-Wiki (Client-Liste von voctoweb), CCC-Hub-Wiki „Apps“ (39C3/40C3), F-Droid, FOSDEM-Liste „Mobile schedule apps“. sourcehut ergab keine Treffer. **Nicht gefunden:** eine native SailfishOS-App, die speziell media.ccc.de abbildet, oder eine native App für den CCC-Congress-Fahrplan.

### 2.2 Native SailfishOS-Kandidaten

| App | Repository / Quelle | Lizenz | Sprache / Framework | Letzter Commit / Release | Arch. / Quelle | Funktionen | Status |
|---|---|---|---|---|---|---|---|
| **SailPipe** (Paket harbour-sailpipe) | https://codeberg.org/flypig/harbour-newpipe | GPLv3 laut Maintainer-Blog (flypig.co.uk, Reihe „Newpipe“) | C++ 35,7 %, C 32 %, QML 27,9 %; Java (NewPipe Extractor) per GraalVM nativ | Letzter Commit 24.11.2026 (Weblate-Übersetzung); 295 Commits, 0 Tags; Release 0.5 am 19.11.2025, OpenRepos-Liste zeigt inzwischen „4.958335“ (Versionsschema unklar) | **nur aarch64**; armv7hl nicht möglich (kein 32-Bit-GraalVM), x86 offen; **nur OpenRepos** (Harbour-Validierung scheitert, Chum baut aus Quellen und das Extractor-Build klappt im SDK nicht) | Streaming und Download von Video/Audio, Suche, Filter, Kanäle, Playlists ansehen, Kommentare; Dienste YouTube, SoundCloud, media.ccc.de, Bandcamp; keine Anmeldung → keine eigenen Playlists | aktiv (verifiziert) |
| **SailReel** | https://github.com/shano/harbour-sailreel (Fork von harbour-newpipe) | GPLv3 (README, OpenRepos) | Silica, yt-dlp + NewPipe Extractor | GitHub-Release v0.7.4 (25.08.); OpenRepos führt harbour-sailreel-0.7.5-1 vom 25.08.2026 | aarch64 und armv7hl (README); OpenRepos | YouTube-Fokus, MPRIS, Download über Transfer Engine; media.ccc.de-Unterstützung **nicht belegt** | laut README überwiegend von KI-Agenten (Claude) geschrieben |
| **FOSDEM Org** (harbour-fosdem-org) | https://codeberg.org/flypig/harbour-fosdem-org | GPLv3 | QML 86,6 %, Python 10,3 % (PyOtherSide) | Commit/Version 0.9.2 am 30.01.2026; Chum 0.8.1 (25.12.2025) [1][2] | noarch; Chum, OpenRepos [3] | Fahrplan nach Tracks, Talk-Details, Favoriten, Kalenderfunktion, Sprecher-Seite [2] | gepflegt (jährlich zur FOSDEM) |
| FOSDEM23 / FOSDEM25 | https://gitlab.com/flypig/harbour-fosdem23, Codeberg flypig/harbour-fosdem25 | GPLv3 | QML/Python | 0.7.5 (2023) / 0.8.1 | noarch; Chum, OpenRepos [4][5][6][7] | wie oben, jahresgebunden | Vorgänger |
| FOSDEM QML | https://gitlab.com/fabrixxm/harbour-fosdem-qml | GPLv3 | QML/Python, Port von delijati/fosdem-qml (Ubuntu Touch) | 19 Commits | Jolla Store | Fahrplan mit Favoriten; Upstream nennt Pentabarf-XML und hält andere Konferenzen für möglich [8][9] | inaktiv (vermutet) |
| SailVideo | https://github.com/edp17/harbour-sailvideo | nicht verifiziert | CMake, QtMultimedia MediaPlayer/VideoOutput | Release 1.0 | nicht verifiziert | Lokale Videos, HTTP/HTTPS-URL-Quellen, SMB, **Resume-Position, Verlauf**, Cover-Steuerung, Sailjail-Deklaration [10] | Referenz für Player + Fortschritt |
| LLs Video Player | OpenRepos | nicht geprüft | GStreamer-basiert | alt | OpenRepos | Generischer Player, Resume nur für lokale Dateien [11] | Referenz, vermutlich unmaintained |

**CCCMedia** wird im c3voc-Wiki als QML-basierter Browser für voctoweb gelistet [12]; Plattform, Repository und Status konnten **nicht verifiziert** werden.

### 2.3 Android-Apps (AppSupport) und Referenzen anderer Plattformen

| App | Quelle | Relevanz | Status |
|---|---|---|---|
| **40C3 Schedule (EventFahrplan)** | https://github.com/EventFahrplan/EventFahrplan, F-Droid `info.metadude.android.congress.schedule` | Fahrplan nach Tag/Raum, Favoriten, Alarme, Kalender, Änderungsverfolgung, c3nav/Engelsystem; **teilt Favoriten mit Chaosflix als Bookmarks**; Apache-2.0, 4.583 Commits [13][14][15] | aktiv; unter AppSupport plausibel, **nicht getestet** |
| **Chaosflix** | https://github.com/NiciDieNase/chaosflix | media.ccc.de-Client mit Watchlist/Bookmarks und „Continue Watching“ (Fire-TV-Version 0.6.0); GitHub-Release 0.5.4 vom 29.12.2019, Play-Store 0.7.2 von 2021 [16][17][18] | veraltet |
| **Chaos TV** (marcohald/mediaCCC) | https://github.com/marcohald/mediaCCC | Kotlin Multiplatform; nutzt `api.media.ccc.de/public/` und `streams/v2.json`; **Resume, „Continue Watching“ (ausgeblendet ab ≥ 97,5 %)**, Room-DB für Wiedergabeverlauf, PiP [19] | Android/iOS; beste Referenz für das Datenmodell |
| NewPipe | Android | unterstützt media.ccc.de; lokale Playlists, Verlauf und Resume sind bekannte NewPipe-Funktionen (hier nicht neu verifiziert) | aktiv |
| cccTV | https://github.com/stefanmedack/cccTV | Android-TV-Client für die voctoweb-API [20][21] | Referenz |
| Kodi-/Plex-Plugin, Chaosflix-Jellyfin-Plugin | c3voc-Wiki; github.com/praetorianer777/chaosflix-jellyfin | Jellyfin-Plugin mit Verlauf/Resume über Jellyfin; Commits mit „Co-Authored-By: Claude“ [22][12][23] | nur Referenz |
| Web/PWA | Skedz (nutzt `schedule.json`), Calendify, HackerTracker, Hub-Fahrplan [24] | im Sailfish-Browser nutzbar, keine Videointegration | sofort nutzbar |

**Kongress (KDE/Kirigami) und Confy (GTK)** wurden für diesen Bericht **nicht geprüft**; Confy steht auf der FOSDEM-Liste als GTK-Mobile/Desktop-App [3]. Beide sind als Portierungsbasis für SailfishOS ohnehin ungeeignet (Toolkit-Wechsel); bestenfalls Referenzen für die Fahrplanlogik.

---

## 3. Funktionsabgleich

Legende: ✅ vorhanden · 🟡 teilweise · ❌ fehlt · Aufwand für den Einbau (S < 1 Woche, M 1–3 Wochen, L > 3 Wochen, Freizeitmaßstab).

| Wunsch | SailPipe | FOSDEM Org | EventFahrplan + Chaosflix (Android) | Chaos TV (Android/iOS) | Neubau |
|---|---|---|---|---|---|
| (1) Videos abspielen | ✅ (media.ccc.de über NewPipe Extractor) | ❌ – L | ✅ (Chaosflix) | ✅ | M |
| (2) Fahrplan gleichzeitig | ❌ – L (neues Datenmodell, Fahrplan-Parser, Split-UI) | ✅ Fahrplan, ❌ Video | 🟡 zwei Apps, kein Split | ❌ | M |
| (3) Merkliste | ❌ (keine eigenen Playlists, da ohne Login) – M | 🟡 Favoriten, aber für Live-Talks | ✅ Bookmarks (Chaosflix), Import aus Fahrplan-Favoriten | 🟡 Verlauf, keine Merkliste belegt *(korrigiert in 8.4)* | S |
| (4) Fortschritt speichern + in Liste zeigen | ❌ (in Quellen nicht verifiziert) – M | ❌ | 🟡 „Continue Watching“ (Chaosflix TV) | ✅ Resume + Continue Watching | S–M |

**Bewertung als Basis:**

- **SailPipe als Upstream:** technisch der einzige native media.ccc.de-Player, aber die Architektur ist auf NewPipe-Dienste ausgerichtet, nicht auf Konferenzen/Fahrpläne. Merkliste und Resume wären als lokale Features denkbar (sinnvoller Beitrag), der Fahrplan passt nicht in die App. Hinzu kommen die Build-Komplexität (GraalVM, nur aarch64, kein Chum-Build, keine Harbour-Fähigkeit) und die Codeberg-KI-Regel. → **Kleiner Upstream-Beitrag (Resume/Watch-Later) nur nach Rücksprache mit flypig.**
- **FOSDEM Org als Fork:** gute Silica-Struktur für Fahrplan, Favoriten und Kalender, GPLv3, kleines Projekt. Aber Pentabarf/FOSDEM-spezifische Annahmen und kein Player. → **Referenz bzw. Code-Spender** für den Fahrplan-Teil (dann GPLv3 übernehmen).
- **Neubau:** Die voctoweb-API ist schlank (REST/JSON oder GraphQL, direkte MP4-/WebM-URLs), QtMultimedia ist Harbour-erlaubt, eigene Persistenz ist trivial. Ein Neubau umgeht Java/GraalVM, läuft auf allen Architekturen (aarch64, armv7hl, i486) und kann in den Jolla Store. → **Empfohlen.**

---

## 4. KI-Beitragsrichtlinien

### 4.1 Projekte

| Projekt | Ergebnis | Beleg / Anmerkung |
|---|---|---|
| SailPipe (flypig/harbour-newpipe) | **keine Aussage** | README nennt nur Mitwirkende und Weblate; keine CONTRIBUTING, AGENTS.md oder CLAUDE.md; Issue-Templates unter `.forgejo/issue_template` nicht inhaltlich geprüft. Hosting auf Codeberg → deren Terms of Use gelten [25] |
| FOSDEM Org (flypig/harbour-fosdem-org) | **keine Aussage (nicht geprüft)** | Codeberg → Codeberg-ToS gelten |
| EventFahrplan | **keine Aussage festgestellt** | README verweist auf einen Contribution Guide; dessen KI-Passagen konnten nicht gelesen werden [26] |
| Chaosflix | **nicht geprüft** | Projekt wirkt inaktiv |
| voctoweb (voc/voctoweb, GPL-3.0) | **nicht geprüft** | nur API-Konsument, kein Beitrag nötig |
| SailReel | de facto KI-entwickelt, offen deklariert | Hinweis im README [27] |

Fehlende Regeln sind **keine Erlaubnis**. Vor jedem Pull Request mit Claude-Code-Anteil sollte ein Issue/eine Nachricht an den Maintainer gehen („Ich würde X mit KI-Unterstützung umsetzen, Kennzeichnung per `Assisted-by:`/`Co-Authored-By:` – ist das ok?“).

### 4.2 Plattformen und Umfeld

| Plattform | Regel | Bedeutung für dich |
|---|---|---|
| **Codeberg** | Die Terms of Use (neuer Punkt 7) untersagen Projekte, deren Code überwiegend von generativer KI stammt; begründet wird das mit unklarem Urheberrechtsstatus und fehlender Absicherung gegen schädlichen Code. Quelle: The Register, 23.07.2026, mit Verweis auf Commit 96fac426. Mitgliederabstimmung 358 : 144 bei 14 Enthaltungen, Abschluss 22.07.2026. Kleine KI-Anteile bleiben zulässig; eine Massenlöschung ist laut The Register nicht zu erwarten | Ein überwiegend mit Claude Code gebautes eigenes Projekt **nicht** auf Codeberg hosten; Beiträge zu Codeberg-Projekten nur in kleinem, reviewtem Umfang |
| **GitHub / GitLab** | keine Plattformbeschränkung für KI-Code bekannt (GitHub integriert Copilot selbst) [28] | geeignet für den Neubau inkl. CI |
| **SailfishOS:Chum** | keine Sperre; laut Chum-Maintainer nephros (Forum, 02.10.2026) sollen Entwickler im „Chum Meta“-Teil freiwillig Angaben machen können; Opt-in-Kennzeichnung KI-codierter Pakete angekündigt [29] | freiwillig kennzeichnen – empfohlen |
| **OpenRepos** | keine offizielle Regel gefunden; der Forumsthread „OpenRepos: AI Created Apps“ (forum.sailfishos.org/t/26450) diskutiert Kennzeichnung, eigene Kategorie oder Ausschluss | offen; transparent im Beschreibungstext angeben |
| **Jolla Harbour** | keine Aussage zu KI-Code gefunden | Validierung prüft APIs/Pakete, nicht die Herkunft [30] |
| **forum.sailfishos.org** | keine Moderationsregel, aber kontroverse Debatte samt Umfrage [31][32] | Akzeptanz in der Community ist gemischt – Offenheit und gute Code-Qualität sind entscheidend |

---

## 5. Technische Grundlagen

### 5.1 media.ccc.de / voctoweb-API

**Datenmodell:** Jeder Talk („event“) gehört zu genau einer Konferenz („conference“) und hat mehrere Dateien („recordings“): Video- und Audiofassungen in verschiedenen Formaten und Sprachen (Live-Übersetzung), Untertitel als SRT, Folien als PDF [33][34]. Server-Software: voctoweb, GPL-3.0 [35].

**REST/JSON (stabil, „discoverable“ ab `https://api.media.ccc.de/public/conferences`)** [35]:

```
GET /public/conferences                 # nur Konferenzen mit Aufzeichnungen
GET /public/conferences?include_empty=true
GET /public/conferences/:acronym        # z. B. 39c3 → inkl. events
GET /public/events/:guid                # Event inkl. recordings[]
GET /public/events/recent
GET /public/events/search?q=:term
GET /public/recordings/:id
```

- Paginierung bei events/recordings per **RFC-5988-Link-Header** (`?page=N`) [35].
- Event per numerischer ID und per guid gleichwertig abrufbar [35].
- Recording-Felder, die in der Praxis genutzt werden: `folder` (z. B. `h264-hd`), `mime_type` (z. B. `video/mp4`), `language` (z. B. `deu-eng` bei Mehrsprachigkeit), `recording_url`; am Event `original_language` [36]. Dauer in Sekunden [33].
- MP4-Dateien können laut media.ccc.de-Beschreibung **mehrere Tonspuren** enthalten, wenn Live-Übersetzungen vorliegen [37].

**GraphQL (`https://media.ccc.de/graphql`, Apollo Federation):** Talks heißen dort `lecture`, Dateien `resources` [35]. Beispiel aus dem README:

```graphql
query {
  lectureBySlug(slug: "36c3-10652-bahnmining_-_punktlichkeit_ist_eine_zier") {
    guid title subtitle persons slug originalLanguage
    video(prefer: [AV1, WEBM]) { label url mimeType }
    videos { label url mimeType }
  }
}
```

Für ein Gerät ohne gesicherte AV1/VP9-Hardwaredekodierung sollte die App **H.264/MP4 bevorzugen** (siehe 5.4). Zusätzlich gibt es einen vollständigen Datendump (`voctoweb.dump.tar.gz`) für Statistik/Offline-Analysen [34].

**Nutzung/Lizenz:** Die media.ccc.de-Beschreibung lädt ausdrücklich zum Download ein [37]. Die Lizenz der Inhalte ist pro Talk unterschiedlich und **hier nicht verifiziert** – vor Offline-/Caching-Features prüfen und in der App anzeigen.

### 5.2 Livestreams und Relive

- `https://streaming.media.ccc.de/streams/v2.json` listet alle konfigurierten Räume und Streams maschinenlesbar. Versionierungszusage: In v2 werden keine Felder entfernt oder umgedeutet, neue Felder können hinzukommen; eine formale Spezifikation steht laut README noch aus [38].
- Inhalte laut Client-Implementierungen: Räume, HLS-URLs, aktueller/nächster Talk [19]; historisch zusätzlich WebM-, MP3- und Opus-Streams sowie übersetzte Tonspuren [39].
- 40C3-Räume laufen unter `https://streaming.media.ccc.de/40c3/<raum>` (z. B. access), inklusive direkter HLS-Links [40].
- **HLS Relive** (zeitversetztes Ansehen vor dem Release) ist im c3voc-API-Wiki aufgeführt; Endpunkt-Details nicht verifiziert [41].

### 5.3 Fahrplan 40C3 und Verknüpfung mit Aufzeichnungen

**40C3:** 27.–30.12.2026 in den Hamburger Messehallen, Motto „Model Citizens“, fünf Säle (access, distribute, fork, inspect, modify) [42][43][44].

| Quelle | URL |
|---|---|
| Fahrplan (Hauptsäle) | `https://fahrplan.events.ccc.de/congress/2026/schedules/fahrplan.xml` · `.json` · `fahrplan.v2.json` |
| Merged Schedule (inkl. Assemblies, SoS; archiviert) | `https://fahrplan.events.ccc.de/congress/2026/schedules/schedule.xml` · `.json` · `schedule.v2.json` |
| Hub-API (Teilmengen, iCal, **Favoriten**) | `https://api.events.ccc.de/congress/2026/` (Doku unter `/docs`) [45] |
| Datenfluss-Doku | c3voc-Wiki `events:40c3:schedule` [45] |

**Neu: Schedule2.** Erstmals produktiv beim 40C3, Nachfolger von schedule.xml/json, noch als **Beta** markiert (kleine, nicht brechende Ergänzungen möglich); die klassischen Formate bleiben parallel verfügbar. Spezifikation im GitHub-Repository voc/schedule [45].

**Verknüpfung Fahrplan ↔ Aufzeichnung:** voctoweb-Konferenzen werden mit einer `schedule_url` angelegt, und Events werden mit der guid aus dem Fahrplan importiert. Der Abruf `media.ccc.de/public/events/<guid aus schedule.xml>` wird in bestehenden Import-Skripten genau so genutzt [36][46]. → **Primärschlüssel für die App: die Event-guid.** Fallback: Slug (`<acronym>-<id>-<titel>`), dann Titel/Personen-Matching.

**Fallstricke:**

- URL-Struktur ändert sich: 39C3 lag unter `/congress/2025/fahrplan/schedules/schedule.xml`, 40C3 unter `/congress/2026/schedules/…` [24][45] → URLs nicht hart codieren, sondern konfigurierbar bzw. über eine Konferenzliste.
- Nicht alles wird aufgezeichnet (z. B. Einträge mit „no recording“, Self-Organized Sessions, Assemblies) [40].
- Aufzeichnungen erscheinen zeitverzögert; erst Relive, später Release. Der Status „noch nicht verfügbar“ muss modelliert werden.
- Fahrpläne ändern sich während des Congress (Raum/Zeit) [45] → periodisch neu laden, Versionsfeld beachten.
- Sprachen: Recording-`language` kann mehrere Codes enthalten [47]; Tonspurwahl ist nötig.

### 5.4 SailfishOS-Plattform

| Thema | Stand | Quelle / Sicherheit |
|---|---|---|
| OS-Version | **5.1.0.11 „Pispala“**, für alle freigegeben am 16.06.2026 [48]; 5.2 „Finlayson“ (5.2.0.x) zunächst nur für das Jolla Phone, inzwischen breiter | verifiziert (Release Notes) [48] |
| Toolchain in 5.1 | GCC 13.4.0, CMake 3.31.8, GStreamer 1.26.11, PulseAudio 17.0, SQLite 3.50.4, Python 3.11.15 | verifiziert |
| Qt | Qt 5; Harbour erlaubt QtMultimedia-Imports 5.0–5.6 → API-Niveau Qt 5.6 | aus Harbour-Allowlist abgeleitet [49][50] |
| SDK | Sailfish SDK 3.13.5 (06.07.2026), Targets passend zu 5.1.0 [51] | verifiziert |
| Video | QtMultimedia `MediaPlayer` + `VideoOutput` auf GStreamer-Basis (in SailVideo genutzt) | verifiziert |
| Codecs | H.264/MP4 ist der sichere Standard; VP9 existiert, verursachte aber Abstürze auf dem Jolla C2 (in 5.1 behoben); AV1, Hardwaredekodierung und HLS-Stabilität sind **geräteabhängig, nicht verifiziert** | teilweise |
| Mehrere Tonspuren/Untertitel | QtMultimedia 5.6 bietet keine komfortable Spurwahl; mehrsprachige MP4 → ggf. eigene GStreamer-Anbindung (nicht Harbour-konform) oder separate Recordings je Sprache; Untertitel als SRT selbst rendern | Einschätzung |
| Display-Blanking | `Nemo.KeepAlive 1.2` (QML) und `libkeepalive` sind Harbour-erlaubt | verifiziert |
| MPRIS / Medientasten | `Amber.Mpris` (amber-qml-plugin-mpris) erlaubt; `Sailfish.Media` erlaubt, aber ohne Stabilitätsgarantie [52] | verifiziert |
| Persistenz | `QtQuick.LocalStorage` und `libQt5Sql` erlaubt | verifiziert |
| Neu in 5.1 für Harbour | `Nemo.Time`, Mimehandler als Provides | verifiziert |
| Sailjail | Berechtigungen im `.desktop` unter `[X-Sailjail]`, **Semikolon-getrennt** (`Permissions=Internet;…`) | verifiziert |
| Android AppSupport | LXC-Container; Bluetooth-Passthrough als Beta seit 5.1 [53] | verifiziert |

**Build/CI:** Sailfish SDK lokal (Docker-basiert) und Docker-Images der Community für CI (GitHub Actions/GitLab CI). SailPipe bringt ein eigenes `Dockerfile` mit [25], andere Projekte bauen auf Community-Images auf. Für Harbour-Konformität in CI kann die Allowlist aus `sailfishos/sdk-harbour-rpmvalidator` (allowed_qmlimports.conf, allowed_requires.conf) direkt geprüft werden; konkrete Image-Namen bitte vor Einsatz verifizieren [54][50][30].

### 5.5 UI-Machbarkeit „Video + Fahrplan gleichzeitig“

- **Hochformat:** Player oben im 16:9-Streifen (auf einem 6"-Gerät grob 1/3 der Höhe), darunter `SilicaListView` mit Fahrplan des Tages/Raums, „Jetzt/Als Nächstes“ fixiert. Gut machbar mit Standard-Silica.
- **Querformat:** Vollbild-Video; Fahrplan als ausziehbares `DockedPanel` oder Overlay.
- **Mini-Player:** `DockedPanel` am unteren Rand, während man im Fahrplan blättert; die Wiedergabe läuft in einem app-weiten `MediaPlayer`-Singleton weiter.
- **Cover:** `CoverBackground` mit Titel, Fortschrittsbalken und `CoverActionList` (Play/Pause, +30 s).
- **Hintergrund:** Audio läuft bei minimierter App in der Regel weiter; Video-Rendering pausiert. Für „nur Ton“ (z. B. Übersetzungsspur) Audio-Recording wählen (vermutet, auf Gerät testen).

---

## 6. Umsetzungsvorschlag

### 6.1 Empfohlener Weg: Neubau

**Begründung:** (a) Keine vorhandene App deckt mehr als einen der vier Wünsche ab; (b) SailPipe ist durch GraalVM/Java, aarch64-only und fehlende Harbour-Fähigkeit eine schwere Basis; (c) die voctoweb-API ist klein und stabil; (d) alle benötigten Bausteine stehen auf der Harbour-Allowlist; (e) bei Entwicklung mit Claude Code ist GitHub/GitLab als Host unproblematisch, Codeberg nicht.

**Parallel sinnvoll:** flypig fragen, ob ein kleines „Watch later + Resume“-Feature in SailPipe willkommen ist (mit KI-Kennzeichnung), und den Fahrplan-Parser aus FOSDEM Org als GPLv3-Code übernehmen, sofern die App GPLv3 wird.

### 6.2 Architektur

```
harbour-c3media/
├── src/                      # C++ (Qt 5.6-kompatibel)
│   ├── api/VoctowebClient    # QNetworkAccessManager, JSON, Link-Header-Paginierung
│   ├── api/StreamsClient     # streams/v2.json
│   ├── schedule/Parser       # schedule.json (später Schedule2 v2.json), XML-Fallback
│   ├── db/Store              # QtSql/SQLite, Migrationen
│   └── models/*              # QAbstractListModel für Konferenzen, Talks, Merkliste, Fahrplan
├── qml/
│   ├── pages/  (Conferences, Talks, TalkDetail, Player, Schedule, Watchlist, Settings)
│   ├── components/ (MiniPlayer, ProgressBadge, ScheduleRow)
│   └── cover/CoverPage.qml
├── rpm/harbour-c3media.spec
└── harbour-c3media.desktop   # [X-Sailjail] Permissions=Internet;… OrganizationName/ApplicationName
```

- Player: ein globales `MediaPlayer`; Position alle 10 s und bei Pause/Seek/Stop/App-Deaktivierung persistieren.
- `KeepAlive.DisplayBlanking.preventBlanking = player.playbackState === MediaPlayer.PlayingState`.
- MPRIS über `Amber.Mpris`.
- Netzwerk-Cache: Konferenz-/Eventlisten mit ETag/Timestamp in SQLite cachen.

### 6.3 Datenmodell (SQLite)

> Überholt durch Abschnitt 10.

```sql
CREATE TABLE talk (
  guid            TEXT PRIMARY KEY,      -- voctoweb event guid == Fahrplan-guid
  slug            TEXT,
  conference      TEXT,                  -- acronym, z. B. "40c3"
  title           TEXT NOT NULL,
  persons         TEXT,                  -- JSON-Array
  duration_s      INTEGER,               -- aus API; Fallback: MediaPlayer.duration
  thumb_url       TEXT,
  original_lang   TEXT,
  frontend_link   TEXT,
  fetched_at      INTEGER
);

CREATE TABLE watchlist (
  guid            TEXT PRIMARY KEY REFERENCES talk(guid),
  added_at        INTEGER NOT NULL,
  note            TEXT,
  source          TEXT,                  -- 'manual' | 'schedule_favorite' | 'import'
  sort_key        INTEGER
);

CREATE TABLE progress (
  guid            TEXT PRIMARY KEY REFERENCES talk(guid),
  position_ms     INTEGER NOT NULL DEFAULT 0,
  duration_ms     INTEGER,
  status          TEXT NOT NULL DEFAULT 'unwatched', -- unwatched|in_progress|watched
  recording_id    INTEGER,               -- zuletzt gewählte Datei/Sprache
  language        TEXT,
  last_watched_at INTEGER,
  watch_count     INTEGER NOT NULL DEFAULT 0
);

CREATE TABLE schedule_event (
  guid            TEXT PRIMARY KEY,
  conference      TEXT, day INTEGER, room TEXT,
  start_utc       INTEGER, duration_s INTEGER,
  title           TEXT, do_not_record INTEGER DEFAULT 0,
  schedule_version TEXT
);
```

Regeln: `status = 'watched'`, wenn Position ≥ 95 % der Dauer (Chaos TV nutzt 97,5 %) [19]; Resume setzt 5 s vor der gespeicherten Position an; `in_progress` ab > 30 s [55]. Fortschrittsanzeige in der Merkliste als `ProgressBar` plus „noch 23 min“. Fahrplan-Favoriten können per Knopfdruck in die Merkliste übernommen werden (`source='schedule_favorite'`); sobald voctoweb eine Aufzeichnung für die guid liefert, wird sie abspielbar markiert.

### 6.4 MVP und Ausbaustufen

> Überholt durch Abschnitt 11.

| Stufe | Umfang |
|---|---|
| **MVP (0.1)** | Konferenzliste → Talks → Detail → Player (H.264 MP4, Sprachwahl über Recording); Merkliste; Resume und Fortschrittsbalken; Suche; KeepAlive; Cover |
| 0.2 | Fahrplan (schedule.json, konfigurierbare URL), Split-View Hochformat, Mini-Player, „Favorit → Merkliste“, Status „Aufzeichnung verfügbar“ |
| 0.3 | Livestreams (streams/v2.json, HLS), Relive, MPRIS, Untertitel (SRT) |
| 0.4 | Schedule2 (v2.json), Hub-API-Favoriten-Sync (Login), Export/Import der Merkliste (JSON, NewPipe-kompatibel prüfen), Downloads |
| später | Harbour-Einreichung, Chum-Paket, Übersetzungen (Weblate) |

### 6.5 Akzeptanzkriterien (MVP)

1. Ein 40C3- bzw. 39C3-Talk lässt sich aus der Konferenzliste in ≤ 3 Taps starten.
2. Nach App-Neustart startet derselbe Talk ±5 s an der letzten Position.
3. Die Merkliste zeigt pro Talk Status und Fortschritt in Prozent/Restzeit; Sortierung nach „zuletzt gesehen“.
4. Das Display bleibt während der Wiedergabe an und schaltet bei Pause wieder normal ab.
5. Der RPM-Validator meldet keine unerlaubten Imports, Abhängigkeiten oder Berechtigungen.
6. Builds für aarch64, armv7hl und i486 in CI grün.
7. Kein Netzwerkzugriff außer zu media.ccc.de-, cdn.media.ccc.de-, streaming- und fahrplan-Hosts.

### 6.6 Lizenzfragen

- Eigener Code: GPLv3 empfohlen (kompatibel mit FOSDEM Org/voctoweb-Umfeld; nötig, falls FOSDEM-Org-Code übernommen wird).
- SailPipe-Code ist laut Maintainer flypig GPLv3 und damit bei einer GPLv3-App übernehmbar; die LICENSE-Datei vor Übernahme gegenprüfen.
- Inhalte: Lizenz der Talks pro Event anzeigen; Logos/Voctocat: cccTV nennt für das Voctocat-Logo CC BY-NC-SA 4.0 [21] → nicht als App-Icon im Store verwenden, ohne zu klären. *Geklärt am 29.12.2026: Der Urheber nennt CC BY-SA 4.0, das App-Symbol baut darauf auf, siehe `icons/LICENSE.md`.*
- KI-Anteil: im README offen deklarieren; bei Chum die Opt-in-Kennzeichnung nutzen.

### 6.7 Risiken

| Risiko | Gegenmaßnahme |
|---|---|
| Codec-/Hardware-Unterschiede (VP9/AV1, HLS) | H.264 bevorzugen, Formatwahl in Einstellungen, auf Xperia 10 II–V, Jolla C2 und Jolla Phone testen |
| Mehrsprachige MP4-Tonspuren in QtMultimedia nicht wählbar | separate Sprach-Recordings nutzen; Audio-Only-Fallback |
| Schedule2 noch Beta, URLs ändern sich jährlich | Parser defensiv, klassisches JSON als Fallback, URL-Konfiguration |
| Community-Akzeptanz KI-Code | Transparenz, kleine reviewte Commits, Tests |
| Harbour-Restriktionen (z. B. keine eigene GStreamer-Pipeline) | Kern Harbour-konform halten; erweiterte Features ggf. nur in OpenRepos/Chum-Variante |

### 6.8 Offene Fragen

- Welche Content-Lizenz liefern die API-Felder je Event, und ist Caching/Download dadurch abgedeckt?
- Unterstützen SFOS 5.1/5.2 HLS (Livestream) und AV1 auf den Zielgeräten stabil?
- Soll die Merkliste mit dem Hub-Favoriten-API synchronisieren (Login nötig) oder rein lokal bleiben? *(entschieden in ADR-010)*
- Ist flypig offen für ein Watch-Later/Resume-Feature in SailPipe mit KI-Unterstützung?
- Bestätigt die LICENSE-Datei von harbour-newpipe die vom Maintainer genannte GPLv3?

### 6.9 Nächste Schritte

> Aktualisiert in Abschnitt 11.

1. Repository auf GitHub oder GitLab anlegen, `CLAUDE.md`/`AGENTS.md` mit Harbour-Allowlist, Qt-5.6-Grenze und Sailjail-Regeln befüllen.
2. API-Spike: `curl https://api.media.ccc.de/public/conferences/39c3` und `…/public/events/<guid>` gegen einen Eintrag aus `schedule.json` des 40C3 prüfen (guid-Match verifizieren).
3. Player-Spike auf dem Gerät: H.264-HD-MP4, WebM, HLS-Livestream (`streaming.media.ccc.de/40c3/…`), Messung von Seek und Resume.
4. MVP gemäß 6.4 bauen, CI mit RPM-Validator.
5. Maintainer-Kontakt: flypig (SailPipe, FOSDEM Org) wegen Kooperation und KI-Regeln; Chum-Team wegen Kennzeichnung.

---

## 7. Einschränkungen der Recherche

- Der Jolla Store hat keine Web-Oberfläche; dort könnte eine App existieren, die in Forum, OpenRepos, Chum und Codehostern nicht auftaucht.
- Mehrere Angaben stammen aus Snippets oder Sekundärquellen (z. B. Codeberg-ToS über The Register vom 23.07.2026, SailPipe-Versionsnummer „4.958335“, SailPipe-Lizenzangabe aus dem Maintainer-Blog); sie sind als solche gekennzeichnet.
- Die KI-Richtlinien von FOSDEM Org, Chaosflix, voctoweb und der Contribution Guide von EventFahrplan wurden nicht vollständig gelesen; „keine Aussage“ bedeutet hier „nicht gefunden“, nicht „erlaubt“.
- Lauffähigkeit der Android-Apps unter AppSupport wurde nicht getestet.
- Codec- und HLS-Aussagen für SailfishOS sind gerätespezifisch und müssen auf der Zielhardware verifiziert werden.

### Quellen zu Teil A

- [1] https://sailfishos-chum.github.io/apps/harbour-fosdem-org/
- [2] https://codeberg.org/flypig/harbour-fosdem-org
- [3] https://fosdem.org/2026/schedule/mobile/
- [4] https://gitlab.com/flypig/harbour-fosdem23
- [5] https://openrepos.net/content/flypig/fosdem23
- [6] https://sailfishos-chum.github.io/apps/harbour-fosdem23/
- [7] https://sailfishos-chum.github.io/apps/harbour-fosdem25/
- [8] https://gitlab.com/fabrixxm/harbour-fosdem-qml
- [9] https://lists.fosdem.org/pipermail/fosdem/2020q1/003035.html
- [10] https://github.com/edp17/harbour-sailvideo
- [11] https://openrepos.net/comment/9244
- [12] https://c3voc.de/wiki/software:voctoweb
- [13] https://m.apkpure.com/38c3-schedule/info.metadude.android.congress.schedule
- [14] https://fossdroid.com/a/34c3-schedule.html
- [15] https://f-droid.org/en/packages/info.metadude.android.congress.schedule/
- [16] https://github.com/NiciDieNase/chaosflix
- [17] https://www.amazon.com/FelixB%C3%BCrkle-Chaosflix/dp/B06Y3GYYGB
- [18] https://apkcombo.com/chaosflix/de.nicidienase.chaosflix/
- [19] https://github.com/marcohald/mediaCCC
- [20] https://github.com/stefanmedack/voctoweb
- [21] https://github.com/stefanmedack/cccTV
- [22] https://github.com/praetorianer777/chaosflix-jellyfin/pull/74
- [23] https://github.com/praetorianer777/chaosflix-jellyfin
- [24] https://events.ccc.de/congress/2025/hub/en/wiki/apps/source
- [25] https://codeberg.org/flypig/harbour-newpipe
- [26] https://github.com/EventFahrplan/EventFahrplan
- [27] https://github.com/shano/harbour-sailreel
- [28] https://wimantis.ninja/codeberg-draws-a-hard-line-no-more-mostly-ai-written-repositories/
- [29] https://forum.sailfishos.org/t/apps-and-ai-a-lot-of-opinions/33447?page=7
- [30] https://github.com/Zesseth/Sahkonseuranta/pull/30
- [31] https://forum.sailfishos.org/t/apps-and-ai-a-lot-of-opinions/33447
- [32] https://forum.sailfishos.org/t/poll-do-you-approve-of-sfos-apps-developed-with-ai/30305
- [33] https://github.com/percidae/media.ccc.de
- [34] https://github.com/voc/voctoweb/blob/main/README.md
- [35] https://github.com/voc/voctoweb
- [36] https://github.com/saerdnaer/tib_av-portal_import/blob/master/transfer_to_tib-av-portal.py
- [37] https://alternativeto.net/software/media-ccc-de/about
- [38] https://github.com/voc/streaming-website
- [39] https://gist.github.com/MaZderMind/a91f242efb2f446a2237d4596896efd6
- [40] https://streaming.media.ccc.de/40c3/access
- [41] https://c3voc.de/wiki/api
- [42] https://en.wikipedia.org/wiki/Chaos_Communication_Congress
- [43] https://munderdiffl.in/blog/40c3-schedule-watch-plan/
- [44] https://calendify.com/event/q5D4xRzyMbG?hl=en
- [45] https://events.ccc.de/congress/2026/hub/en/wiki/schedule/
- [46] https://freesoft.dev/program/44450190
- [47] https://github.com/voc/voctoweb/issues/107
- [48] https://forum.sailfishos.org/t/release-notes-pispala-5-1-0-11-early-access/29751
- [49] https://sailfishos.org/wiki/Harbour_Allowed_APIs
- [50] https://github.com/sailfishos/sdk-harbour-rpmvalidator/blob/master/allowed_qmlimports.conf
- [51] https://forum.sailfishos.org/t/release-notes-sailfish-sdk-3-13/30094
- [52] https://sailfishos.org/develop/docs/sailfish-media/
- [53] https://en.wikipedia.org/wiki/Sailfish_OS
- [54] https://github.com/sailfishos/sdk-harbour-rpmvalidator/blob/master/allowed_requires.conf
- [55] https://github.com/knrerikh/saltplayer/pull/62

---

# Teil B – App-Entwurf und Architekturentscheidungen

Stand: 27.12.2026. Ein ADR (Architecture Decision Record) hält eine Entscheidung mit Anlass und Folgen fest. Später können die ADRs einzeln nach `docs/adr/` wandern.

**Begriff (28.12.2026):** Was Teil A und B „Talk“ nennen, heißt in App, Code und ADRs **Session** (siehe `GLOSSARY.md`). Gemeint ist jeder Fahrplaneintrag, auch Workshops und SoS. Die Tabelle `talk` in Abschnitt 10 wird beim Bau `session` heißen.

**Status:** *Angenommen* = von Nano entschieden. *Vorgeschlagen* = technischer Vorschlag, noch zu bestätigen. Enthält ein angenommenes ADR Details, die Nano nicht selbst festgelegt hat, stehen sie unter „Vorschlag zur Umsetzung“.

## 8. Anforderungen

### 8.1 Funktionen

| Nr. | Anforderung | ADR |
|---|---|---|
| F1 | Fahrplan filtern: nur aufgezeichnete Talks (Remote-Modus), nur nicht aufgezeichnete (On-Event-Modus) oder alle | 003 |
| F2 | Talks im Fahrplan markieren; die Markierungen bilden die Watchlist | 004 |
| F3 | Fortschritt pro Talk in der Watchlist anzeigen | 005 |
| F4 | Talk ab einem Schwellwert automatisch als vollständig gesehen werten | 005 |
| F5 | Aufzeichnung nach dem Talk direkt aus der Watchlist abspielen | 009 |
| F6 | Vor Beginn markierter Talks benachrichtigen, mit Link zum Livestream | 006 |
| F7 | Bei Talks ohne Aufzeichnung den Raum anzeigen | 006 |
| F8 | Vorlaufzeit der Benachrichtigung zentral einstellen (Minuten vor Beginn) | 006 |
| F9 | Benachrichtigen, wenn Raum oder Zeit sich ändern oder ein Talk ausfällt | 008 |
| F10 | Markierungen und Fortschritt als Datei exportieren und importieren | 010 |
| F11 | Spätes Feature: c3nav-Anbindung, erst wenn alles andere läuft | 011 |
| F12 | Zusätzliche Meldung genau zum Beginn, in den Modi Remote und Alle, nur bei Talks mit Livestream | 006 |
| F13 | Raum in der Meldung auch bei aufgezeichneten Talks, in den Modi On Event und Alle | 006 |
| F14 | Bevorzugte Tonspur einstellen, Standard Originalsprache | 012 |
| F15 | Spätes Feature: Talks zum Offline-Ansehen herunterladen | 013 |

### 8.2 Entscheidungen aus den Fragerunden

| Frage | Antwort |
|---|---|
| Erinnerungen bei beendeter App | Zwei Paketvarianten: Jolla Store ohne Dienst, OpenRepos/Chum mit Dienst |
| Unklarer Aufzeichnungsstatus | In beiden Modi zeigen und markieren |
| Umfang des Fahrplans | Alles, inklusive Assemblies und Self-Organized Sessions (SoS) |
| Schwellwert „gesehen“ | Einstellbar, Standard 97,5 % |
| Gesehene Talks | In den Bereich „Gesehen“ verschieben |
| Weitere Meldungen | Raum/Zeit geändert, Talk fällt aus. Keine Meldung für „Aufzeichnung verfügbar“ oder Überschneidungen |
| Veranstaltungen | Zuerst Congress, erweiterbar gebaut |
| Abgleich | Nur lokal, mit Export/Import als Datei |
| Modus „Alle“ | Ja, als dritter Modus und Standard |
| Meldung genau zum Beginn | Nur im Remote-Modus, dazu im Modus „Alle“; nur bei Talks mit Livestream |
| Raum bei aufgezeichneten Talks | Im On-Event-Modus, dazu im Modus „Alle“ |
| Stumme Zeiten | Keine eigenen, die Systemeinstellung genügt |
| Downloads | Ja, aber erst nach 1.0 |
| Tonspur | Einstellbar, Standard Originalsprache |
| Erstes Testgerät | Jolla Phone (Sep 2026) |
| Paketname (28.12.) | `harbour-chaosfish` |
| Hosting und Build (28.12.) | GitHub mit GitHub Actions, GPLv3; ADR-001 damit angenommen |
| Talks ohne Raum (28.12.) | Gelten als „nicht aufgezeichnet“ (`NO`), ADR-003 Regel 6 |
| Qualität bei mobilen Daten (28.12.) | Immer HD in der Wunschsprache, weil nur HD eine Datei je Sprache hat |

### 8.3 Nachgeprüfte Fakten

Geprüft am 27.12.2026 an Quellcode und Live-Daten. Vom 3,7 MB großen `schedule.v2.json` wurden nur zwei Ausschnitte gelesen.

| Thema | Befund | Quelle |
|---|---|---|
| Aufzeichnung pro Raum | `schedule.conference.rooms[].features.recording` mit `RECORD_BY_DEFAULT` (u. a. die fünf Hauptsäle und CDC Square), `NOT_RECORDED_BY_DEFAULT`, `RECORDING_NOT_POSSIBLE`, `RECORDING_FORBIDDEN`. Bei manchen Räumen fehlt `features` ganz | [B1] |
| Aufzeichnung pro Talk | `flags: ["DO_NOT_RECORD"]`. Laut Schema bedeutet ein fehlendes Flag **nicht**, dass aufgezeichnet wird; das hängt vom Raum ab | [B1][B2] |
| Klassisches Format | Schema kennt `do_not_record` und `do_not_stream` | [B3] |
| Ausfall und Verspätung | `state` mit `CANCELED` (weiter anzeigen, durchgestrichen), `DELAYED` (mindestens 5 min später), `DELETED` (ausblenden) | [B2] |
| Livestream-Zuordnung | `streams/v2.json`: Räume haben `guid`, `slug`, `schedulename`, `link`; `talks.current` und `talks.next` haben eine Talk-`guid` | [B4] |
| c3nav | Kein eigenes Feld. Einige Räume haben in `links[]` einen Eintrag mit `title: "c3nav"` und einer URL `https://40c3.c3nav.de/l/…` | [B1] |
| „Gesehen“-Commit | Chaos TV, Commit `0b90602` vom 20.02.2026: blendet Talks über 97,5 % (`sliderPos` 975 von 1000) aus „Weiterschauen“ aus. Der Verlauf zeigt sie weiter | [B5] |
| Hintergrund-Wecken | `Nemo.KeepAlive` ist für Harbour erlaubt. `BackgroundJob` weckt das Gerät, garantiert aber keine genaue Zeit und startet eine beendete App nicht neu | [B6][B7][B8] |

### 8.4 Korrekturen zu Teil A

- **Chaos TV hat eine Favoritenliste** (Commit `207b75c` vom 21.02.2026). Abschnitt 3 führte sie als nicht belegt.
- **Chaos TV hat keine Lizenzdatei**, und der README-Abschnitt „License“ nennt keine Lizenz. Der Code darf deshalb nicht übernommen werden, nur die Idee. Das Repository enthält eine `CLAUDE.md` und Branches mit dem Präfix `claude/`.
- **Der Fahrplan rückt in das MVP.** In 6.4 kam er erst in Stufe 0.2; die neuen Anforderungen bauen aber alle auf ihm auf.
- **Schedule2 wird die erste Datenquelle**, nicht erst Stufe 0.4. Nur dort sind Raum- und Talk-Angaben zusammen mit `state` sauber definiert.

---

## 9. ADRs

Die ADRs stehen als Einzeldokumente unter [`docs/adr/`](docs/adr/README.md). Dort sind die Befunde der Versuche vom 27.12.2026 eingearbeitet ([Versuchsprotokoll](docs/versuche-2026-12.md)).

| Nr. | Titel |
|---|---|
| [001](docs/adr/0001-native-neuentwicklung-qt-silica.md) | Native Neuentwicklung mit Qt/Silica |
| [002](docs/adr/0002-schedule2-als-fahrplanquelle.md) | Schedule2 als Fahrplanquelle, Veranstaltungen per Konfiguration |
| [003](docs/adr/0003-aufzeichnungsstatus-und-modusfilter.md) | Aufzeichnungsstatus und Modusfilter |
| [004](docs/adr/0004-eine-markierung-watchlist-mit-bereichen.md) | Eine Markierung, eine Watchlist mit Bereichen |
| [005](docs/adr/0005-fortschritt-und-gesehen.md) | Fortschritt und „vollständig gesehen“ |
| [006](docs/adr/0006-beginn-benachrichtigung.md) | Inhalt und Zeitpunkt der Beginn-Benachrichtigung |
| [007](docs/adr/0007-zwei-paketvarianten-erinnerungen.md) | Zwei Paketvarianten für Erinnerungen |
| [008](docs/adr/0008-fahrplan-aktualisierung-aenderungsmeldungen.md) | Fahrplan-Aktualisierung und Änderungsmeldungen |
| [009](docs/adr/0009-vom-livestream-zur-aufzeichnung.md) | Vom Livestream zur Aufzeichnung |
| [010](docs/adr/0010-lokale-daten-export-import.md) | Lokale Daten mit Export und Import |
| [011](docs/adr/0011-c3nav-nach-1-0.md) | c3nav erst nach Version 1.0 |
| [012](docs/adr/0012-tonspur-originalsprache.md) | Tonspur einstellbar, Standard Originalsprache |
| [013](docs/adr/0013-downloads-nach-1-0.md) | Downloads erst nach Version 1.0 |

---

## 10. Datenmodell (ersetzt 6.3)

```sql
PRAGMA journal_mode = WAL;
PRAGMA foreign_keys = ON;

CREATE TABLE conference (
  id               TEXT PRIMARY KEY,        -- "40c3"
  config_json      TEXT NOT NULL,           -- siehe ADR-002
  schedule_version TEXT,
  etag             TEXT,
  fetched_at       INTEGER
);

CREATE TABLE room (
  guid             TEXT PRIMARY KEY,
  conference_id    TEXT NOT NULL REFERENCES conference(id),
  name             TEXT NOT NULL,
  slug             TEXT,
  recording        TEXT,                    -- Rohwert, NULL = keine Angabe
  links_json       TEXT                     -- u. a. c3nav, siehe ADR-011
);

CREATE TABLE talk (
  guid             TEXT PRIMARY KEY,        -- Fahrplan und voctoweb
  conference_id    TEXT REFERENCES conference(id),
  room_guid        TEXT REFERENCES room(guid),
  title            TEXT NOT NULL,
  persons_json     TEXT,
  track            TEXT,
  type             TEXT,
  language         TEXT,
  start_utc        INTEGER,                 -- NULL bei reinen Archiv-Talks
  end_utc          INTEGER,
  state            TEXT,                    -- CANCELED, DELAYED, ...
  do_not_record    INTEGER NOT NULL DEFAULT 0,
  missing_count    INTEGER NOT NULL DEFAULT 0, -- Abrufe ohne diese guid
  voctoweb_slug    TEXT,
  has_recording    INTEGER NOT NULL DEFAULT 0,
  recording_checked_at INTEGER
);
CREATE INDEX idx_talk_start ON talk(conference_id, start_utc);

CREATE TABLE bookmark (
  guid             TEXT PRIMARY KEY REFERENCES talk(guid),
  marked_at        INTEGER NOT NULL,
  seen_room_guid   TEXT,                    -- zuletzt gemeldeter Stand
  seen_start_utc   INTEGER,
  seen_state       TEXT,
  reminded_for_utc INTEGER,                 -- Startzeit der letzten Vorwarnung
  start_notified_for_utc INTEGER            -- Startzeit der letzten Startmeldung
);

CREATE TABLE progress (                     -- unabhängig von bookmark
  guid             TEXT PRIMARY KEY REFERENCES talk(guid),
  position_ms      INTEGER NOT NULL DEFAULT 0,
  duration_ms      INTEGER,
  watched_at       INTEGER,                 -- NULL = nicht vollständig gesehen
  last_watched_at  INTEGER
);

CREATE TABLE setting (key TEXT PRIMARY KEY, value TEXT NOT NULL);
INSERT INTO setting VALUES
  ('reminder_enabled', '1'),
  ('reminder_lead_min', '10'),
  ('watched_threshold', '97.5'),
  ('schedule_mode', 'all'),                 -- all | remote | on_event
  ('audio_language', 'original');           -- original | de | en

-- Status aus ADR-003
CREATE VIEW talk_recording AS
SELECT t.guid,
  CASE
    WHEN t.has_recording = 1 THEN 'YES'
    WHEN t.do_not_record = 1 THEN 'NO'
    WHEN r.recording IN ('RECORDING_FORBIDDEN', 'RECORDING_NOT_POSSIBLE',
                         'NOT_RECORDED_BY_DEFAULT') THEN 'NO'
    WHEN r.recording = 'RECORD_BY_DEFAULT' THEN 'YES'
    WHEN t.room_guid IS NULL THEN 'NO'        -- Regel 6, entschieden 28.12.2026
    ELSE 'UNKNOWN'
  END AS status
FROM talk t LEFT JOIN room r ON r.guid = t.room_guid;
```

Talks werden beim Aktualisieren nie gelöscht, solange eine Markierung oder ein Fortschritt daran hängt.

## 11. Fahrplan der Entwicklung (ersetzt 6.4 und 6.9)

### 11.1 Stufen

| Stufe | Inhalt | ADR |
|---|---|---|
| **0 – Tests** | Fünf kurze Versuche, siehe 11.3 | – |
| **0.1 – Fahrplan** | Laden, speichern, offline zeigen; Modusfilter; Markieren; Raum in den Details | 001–004 |
| **0.2 – Video** | Aufzeichnungen abspielen; Sprachwahl; Fortschritt; Bereiche der Watchlist; „Gesehen“ | 004, 005, 009, 012 |
| **0.3 – Erinnern** | Vorwarnung und Startmeldung je nach Modus; Livestream; Vorlaufzeit; Änderungen und Ausfälle (App läuft) | 006, 008 |
| **0.4 – Dienst** | OpenRepos/Chum-Variante mit Hintergrunddienst | 007 |
| **0.5 – Daten** | Export/Import | 010 |
| **1.0** | Player und Fahrplan gleichzeitig, Cover, Übersetzungen, Store-Einreichung | – |
| **danach** | c3nav, Downloads, Relive, weitere Veranstaltungen | 011, 013 |

### 11.2 Zusätzliche Akzeptanzkriterien

1. Remote zeigt keinen Talk mit Status `NO`, On Event keinen mit `YES`, „Alle“ zeigt jeden Talk. Unklare Talks erscheinen in beiden, sichtbar gekennzeichnet.
2. Eine geänderte Vorlaufzeit gilt sofort für alle noch ausstehenden Erinnerungen.
3. Vorwarnung und Startmeldung kommen je höchstens einmal pro Startzeit. Im On-Event-Modus und bei Talks ohne Livestream kommt keine Startmeldung.
4. Bei Talks ohne Aufzeichnung steht der Raum in jedem Modus in der Benachrichtigung, bei aufgezeichneten Talks nur in On Event und Alle.
5. Bei 97,4 % bleibt ein Talk unter „Weiterschauen“, bei 97,5 % steht er unter „Gesehen“.
6. Öffnen und Schließen des Players ohne Wiedergabe verändert die Position nicht.
7. Eine Raumänderung im Test-Fahrplan löst genau eine Meldung aus.
8. Dienst-Variante: Die Erinnerung kommt auch bei beendeter App und nach einem Neustart des Geräts.
9. Export, Neuinstallation und Import stellen Markierungen und Fortschritt vollständig wieder her.
10. Ohne Änderung der Einstellung startet jeder Talk in der Originalsprache.
11. Alle Kriterien sind auf dem Jolla Phone geprüft.

### 11.3 Versuche vor dem Bau

Zielgerät für alle Versuche auf dem Gerät ist das Jolla Phone (Sep 2026). Ergebnisse: [docs/versuche-2026-12.md](docs/versuche-2026-12.md). Fahrplandaten und guid-Abgleich sind seit dem 27.12.2026 erledigt, die Tonspuren teilweise geklärt.

| Versuch | Frage | Betrifft |
|---|---|---|
| Fahrplandaten | Wie viele Talks haben Status `UNKNOWN`? Unterstützt der Server `ETag`? | 003, 008 |
| guid-Abgleich | Finden 20 Talks des 39C3 per Fahrplan-`guid` ihre Aufzeichnung? | 009 |
| Livestream | Spielt QtMultimedia den HLS-Stream auf dem Jolla Phone? | 006 |
| Tonspuren | Liegen Übersetzungen als eigene Dateien vor oder nur als zweite Tonspur? Welche Spur spielt QtMultimedia? | 012 |
| Wecken | Wie genau weckt `BackgroundJob` bei gesperrtem Gerät, und reicht das für die Startmeldung? Erreichen Dienst und App dieselbe Datenbank? | 007 |

Livestream und Fahrplanänderungen lassen sich am besten testen, solange der 40C3 läuft, also bis zum 30.12.2026. Mindestens `schedule.v2.json` und `streams/v2.json` sollten jetzt mehrfach als Testdaten gespeichert werden.

### 11.4 Offene Fragen

Alle bisher gestellten Fragen zum Funktionsumfang sind beantwortet (8.2). Alles Weitere klären die Versuche in 11.3.

### Quellen zu Teil B

- [B1] https://fahrplan.events.ccc.de/congress/2026/schedules/schedule.v2.json (Auszüge, Stand 27.12.2026)
- [B2] https://github.com/voc/schedule, `validator/json/schema2.json` (Commit a71b7c7)
- [B3] https://github.com/voc/schedule, `validator/json/schema.json`
- [B4] https://streaming.media.ccc.de/streams/v2.json (Stand 27.12.2026)
- [B5] https://github.com/marcohald/mediaCCC/commit/0b90602438ed82facc2f82a9e1f70947a7a12ff5
- [B6] https://sailfishos.org/develop/docs/nemo-qml-plugins-keepalive/qml-nemo-keepalive-backgroundjob.html
- [B7] https://github.com/sailfishos/sdk-harbour-rpmvalidator (Commit f4f0857: `allowed_qmlimports.conf`, `rpmvalidation.sh`)
- [B8] https://github.com/silly82/sailhacontrol (README, Verhalten bei beendeter App)
