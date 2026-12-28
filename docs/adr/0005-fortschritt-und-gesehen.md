---
status: angenommen (97,5 %, einstellbar); Umsetzung vorgeschlagen
---

# ADR-005: Fortschritt und „vollständig gesehen“

**Status:** Angenommen sind der Schwellwert 97,5 % und dass er einstellbar ist, die Umsetzung ist ein Vorschlag.

## Kontext

Vorbild ist der Chaos-TV-Commit `0b90602`. Er behebt auch einen Fehler: Wer eine Seite nur öffnete und wieder zurückging, überschrieb die gespeicherte Position mit 0.

## Entscheidung

Ab 97,5 % der Laufzeit gilt eine Session als gesehen und wandert in den Bereich „Gesehen“. Der Wert lässt sich in den Einstellungen ändern.

## Vorschlag zur Umsetzung

- Einstellbar von 80 % bis 100 % in Schritten von 0,5.
- Gespeichert werden Position und Dauer in Millisekunden, nicht nur ein Prozentwert. So stimmen auch Resume und Restzeit.
- Gespeichert wird alle 10 Sekunden sowie bei Pause, Sprung, Stopp und beim Verlassen der App, aber nur, wenn wirklich abgespielt wurde.
- „Begonnen“ gilt ab 30 Sekunden. Fortgesetzt wird 5 Sekunden vor der gespeicherten Position.
- „Als gesehen markieren“ und „Zurücksetzen“ gibt es auch von Hand.
- Einmal gesehen bleibt gesehen, auch beim erneuten Ansehen oder wenn der Schwellwert geändert wird.
- Livestreams zählen nicht für den Fortschritt, weil sie keine feste Laufzeit haben.

## Folgen

- Bei 60 Minuten Laufzeit sind 97,5 % erst 90 Sekunden vor Schluss erreicht. Wer bei kurzen Videos den Abspann überspringt, bleibt eventuell knapp darunter. Dafür gibt es die Einstellung und das Markieren von Hand.
- Wer direkt ans Ende springt, hat die Session ebenfalls gesehen. Das ist einfach und entspricht dem Vorbild.
