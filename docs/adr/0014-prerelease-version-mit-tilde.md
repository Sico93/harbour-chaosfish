---
status: vorgeschlagen
---

# ADR-014: Prerelease-Zusatz in der RPM-Version, mit Tilde

**Status:** Vorgeschlagen, umgesetzt ab 0.2.0-alpha.1.

## Kontext

Bis 0.1.0-alpha.2 stand der Zusatz im Release-Feld: Tag `0.1.0-alpha.2` ergab `harbour-chaosfish-0.1.0-0.alpha.2.sfos5.2.aarch64.rpm`. Für rpm war das korrekt sortiert, Harpoon hat alpha.2 aber nicht als Update von alpha.1 angeboten (Befund Nano, 28.12.2026, Installation half nur neu).

Grund (Quelltext von Harpoon, `core/src/app/updatestatus.cpp`): Harpoon vergleicht die **Version** des installierten Pakets mit dem Tag des neuesten Releases. `0.1.0` gegen `0.1.0-alpha.2` ergibt „installiert ist neuer“, weil eine Version ohne Zusatz vor jeder Alpha rangiert. Das Release-Feld zählt erst, wenn der Vergleich unentschieden ist. Die Harpoon-README verlangt deshalb: „Raise the package's own version with the tag.“

## Entscheidung

Ein Tag `X.Y.Z-<zusatz>` ergibt die RPM-Version `X.Y.Z~<zusatz>` (Bindestriche im Zusatz werden zu Punkten), das Release-Feld bleibt `1.sfos5.x`. Beispiel: `0.2.0-alpha.1` → `harbour-chaosfish-0.2.0~alpha.1-1.sfos5.2.aarch64.rpm`.

- rpm sortiert `~` vor allem anderen: `0.2.0~alpha.1` < `0.2.0~alpha.2` < `0.2.0`.
- Harpoon liest `~alpha` wie `-alpha` (`normalizeVersionLabel`), also passt die Version zum Tag.

## Verworfen

- **Zusatz im Release-Feld lassen:** Harpoon erkennt Updates nicht (siehe Kontext).
- **Unterstrich oder Punkt statt Tilde:** `0.2.0.alpha.1` sortiert in rpm **nach** `0.2.0`; das fertige Release wäre dann kein Update.

## Folgen

- Der Wechsel kostete einmal einen Versionssprung: `0.1.0~alpha.3` wäre für rpm älter als das installierte `0.1.0-0.alpha.2`. Deshalb geht es mit 0.2.0 weiter.
- GitHub benennt Asset-Dateien mit Sonderzeichen beim Hochladen um. Damit `SHA256SUMS` stimmt, ersetzt der Release-Workflow die Tilde im **Dateinamen** selbst durch einen Punkt: `harbour-chaosfish-0.2.0.alpha.1-1.sfos5.2.aarch64.rpm`. Im Paket bleibt die Version `0.2.0~alpha.1`. Harpoon entscheidet über Updates nach der Paketversion gegen den Tag; den Dateinamen nutzt es nur als Gegenprobe („Paket nicht neuer als installiert“), und dort ist `0.2.0.alpha.2` neuer als `0.2.0~alpha.1`. Nach dem ersten Release auf dem Gerät bestätigen.
