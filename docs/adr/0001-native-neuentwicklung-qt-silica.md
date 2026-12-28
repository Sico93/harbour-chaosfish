---
status: angenommen
---

# ADR-001: Native Neuentwicklung mit Qt/Silica

**Status:** Angenommen (Nano, 28.12.2026).

## Kontext

Keine geprüfte App verbindet Fahrplan, Markierung, Benachrichtigung und Player. SailPipe ist an GraalVM und aarch64 gebunden und liegt auf Codeberg, das überwiegend KI-generierte Projekte ausschließt (Recherche in `c3media-app-entwurf.md`, Teil A).

## Entscheidung

Neue App `harbour-chaosfish` (Paketname festgelegt am 28.12.2026; Arbeitstitel war `harbour-c3media`): C++ für Daten und Logik, QML/Silica für die Oberfläche. Lizenz GPLv3, Hosting auf GitHub, Builds über GitHub Actions mit einem Community-Image des Sailfish SDK, denn auf dem Mac (Apple Silicon) läuft das SDK nicht. Der KI-Anteil wird im README genannt.

## Folgen

- Code aus FOSDEM Org (GPLv3) darf übernommen werden, Code aus Chaos TV nicht: Es hat keine Lizenzdatei.
- Logik wie Statusberechnung, Fortschritt und Änderungserkennung liegt in C++-Klassen ohne Oberfläche und lässt sich deshalb testen. Aus Java-Sicht sind das Services mit Unit-Tests, und QML ist nur die View.

## Verworfene Alternativen

- Beitrag zu SailPipe: Der Fahrplan passt dort nicht hinein.
- Fork von FOSDEM Org: Es fehlt ein Player, und der Code ist auf die FOSDEM zugeschnitten.
