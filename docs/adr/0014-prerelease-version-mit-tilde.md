---
status: angenommen
---

# ADR-014: Releases nur mit Versionsnummer; Zusatz notfalls mit Tilde

**Status:** Angenommen am 28.12.2026: Releases tragen nur die Versionsnummer (`0.2.0`, `0.2.1` …), ohne Alpha-Zusatz. Der Tilde-Weg bleibt für Ausnahmen (etwa einen Release-Kandidaten) im Workflow erhalten.

## Kontext

Bis 0.1.0-alpha.2 stand der Zusatz im Release-Feld: Tag `0.1.0-alpha.2` ergab `harbour-chaosfish-0.1.0-0.alpha.2.sfos5.2.aarch64.rpm`. Für rpm war das korrekt sortiert, Harpoon hat alpha.2 aber nicht als Update von alpha.1 angeboten (Befund Nano, 28.12.2026, Installation half nur neu).

Grund (Quelltext von Harpoon, `core/src/app/updatestatus.cpp`): Harpoon vergleicht die **Version** des installierten Pakets mit dem Tag des neuesten Releases. `0.1.0` gegen `0.1.0-alpha.2` ergibt „installiert ist neuer“, weil eine Version ohne Zusatz vor jeder Alpha rangiert. Das Release-Feld zählt erst, wenn der Vergleich unentschieden ist. Die Harpoon-README verlangt deshalb: „Raise the package's own version with the tag.“

## Entscheidung

**Regel:** Jedes Release bekommt eine eigene Versionsnummer in `Version:` der spec und als Tag, ohne Zusatz. Damit vergleichen rpm und Harpoon dasselbe, und jedes Release ist ein reguläres Release, das Harpoon allen anbietet, nicht nur Nutzern mit eingeschalteten Prereleases.

**Ausnahme mit Zusatz:** Ein Tag `X.Y.Z-<zusatz>` ergibt die RPM-Version `X.Y.Z~<zusatz>` (Bindestriche im Zusatz werden zu Punkten), das Release-Feld bleibt `1.sfos5.x`. Beispiel: `0.2.0-alpha.1` → `harbour-chaosfish-0.2.0~alpha.1-1.sfos5.2.aarch64.rpm`.

- rpm sortiert `~` vor allem anderen: `0.2.0~alpha.1` < `0.2.0~alpha.2` < `0.2.0`.
- Harpoon liest `~alpha` wie `-alpha` (`normalizeVersionLabel`), also passt die Version zum Tag.

## Verworfen

- **Zusatz im Release-Feld lassen:** Harpoon erkennt Updates nicht (siehe Kontext).
- **Unterstrich oder Punkt statt Tilde:** `0.2.0.alpha.1` sortiert in rpm **nach** `0.2.0`; das fertige Release wäre dann kein Update.

## Folgen

- Es geht mit 0.2.0 weiter; das ist für rpm und Harpoon neuer als das installierte `0.1.0-0.alpha.2`.
- Ein Release ist nur noch über die Versionsnummer als Test erkennbar, nicht über einen Zusatz. Solange die Versionsnummer unter 1.0 liegt, gilt die App insgesamt als Vorabversion (README).
- GitHub benennt Asset-Dateien mit Sonderzeichen beim Hochladen um. Damit `SHA256SUMS` stimmt, ersetzt der Release-Workflow die Tilde im **Dateinamen** selbst durch einen Punkt: `harbour-chaosfish-0.2.0.alpha.1-1.sfos5.2.aarch64.rpm`. Im Paket bleibt die Version `0.2.0~alpha.1`. Harpoon entscheidet über Updates nach der Paketversion gegen den Tag; den Dateinamen nutzt es nur als Gegenprobe („Paket nicht neuer als installiert“), und dort ist `0.2.0.alpha.2` neuer als `0.2.0~alpha.1`. Nach dem ersten Release auf dem Gerät bestätigen.
- **Nachtrag 1.0.1 (Jolla Store):** Der Harbour-Validator lässt im Release-Feld nur Ziffern, Punkte und Unterstriche zu, `1.sfos5.1` fällt durch. Der Release-Workflow baut deshalb für 5.1 zusätzlich Pakete mit reinem Release (`harbour-chaosfish-X.Y.Z-1.aarch64.rpm`) und legt sie gesammelt als `harbour-chaosfish-X.Y.Z-harbour.zip` ins Release, nicht als einzelne RPMs: Harpoon sieht weiter nur die `sfos`-Pakete. Geprüft werden sie mit `.github/scripts/harbour-check.sh`, ebenso jeder Build in `build.yml`.
