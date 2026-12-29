---
status: angenommen (Markieren, Bereich „Gesehen“); übrige Bereiche vorgeschlagen
---

# ADR-004: Eine Markierung, eine Watchlist mit Bereichen

**Status:** Angenommen sind das Markieren und der Bereich „Gesehen“, die übrigen Bereiche sind ein Vorschlag. **Abgelöst (0.14.0) durch ADR-015, soweit es um „eine Watchlist“ geht:** Es gibt mehrere Listen, die Watchlist ist ihre Vereinigung. Die Bereiche gelten weiter.

**Umsetzung (0.1.0-alpha.2):** Markieren und eine Watchlist ohne Bereiche, sortiert nach Beginn.

**Umsetzung (0.6.0):** Alle Bereiche, berechnet in `ScheduleModel::watchSection`. Eine vorhandene Aufzeichnung geht vor der Zeit: Eine Session, die schon als Video da ist, steht unter „Weiterschauen“ bzw. „Bereit zum Ansehen“. Ausgefallene Sessions stehen durchgestrichen nach ihrer Zeit. „Vorbei“ heißt in der App „Vorbei, ohne Aufzeichnung“.

## Kontext

Eine markierte Session soll vorher erinnern, währenddessen zum Livestream führen und danach abspielbar sein. Getrennte Listen für Favoriten und Videos müssten ständig miteinander abgeglichen werden.

## Entscheidung

Eine Session wird genau einmal markiert. Die Watchlist ordnet sie automatisch dem passenden Bereich zu.

| Bereich | Bedingung | Hauptaktion |
|---|---|---|
| Läuft jetzt | Beginn ≤ jetzt < Ende | Livestream öffnen oder Raum anzeigen |
| Demnächst | Beginn in der Zukunft | Details, Erinnerung |
| Weiterschauen | Aufzeichnung da, Fortschritt begonnen | Fortsetzen |
| Bereit zum Ansehen | Aufzeichnung da, noch nicht begonnen | Abspielen |
| Wartet auf Aufzeichnung | vorbei, Status `YES` oder `UNKNOWN`, noch kein Video | – |
| Vorbei | vorbei, Status `NO` | Details |
| Gesehen | als gesehen gewertet | Erneut ansehen, Zurücksetzen |

Ausgefallene Sessions bleiben durchgestrichen in der Liste, bis die Markierung entfernt wird.

## Folgen

- Gespeichert werden nur Markierung und Fortschritt. Der Bereich wird berechnet und kann deshalb nicht veralten.
- Wird eine Markierung entfernt, bleibt der Fortschritt erhalten. Wer erneut markiert, macht an derselben Stelle weiter.
- Auch Sessions aus dem media.ccc.de-Archiv ohne Fahrplaneintrag lassen sich markieren.
