---
status: angenommen; Details vorgeschlagen
---

# ADR-006: Inhalt und Zeitpunkt der Beginn-Benachrichtigung

**Status:** Angenommen, die Details sind ein Vorschlag.

## Kontext

Wer remote schaut, braucht den Stream und will den Anfang nicht verpassen. Wer vor Ort ist, braucht rechtzeitig den Raum.

## Entscheidung

Jede markierte Session löst vor Beginn eine **Vorwarnung** aus. Die Vorlaufzeit gilt zentral für alle Sessions. Je nach Modus aus [ADR-003](0003-aufzeichnungsstatus-und-modusfilter.md) kommt genau zum Beginn eine **Startmeldung** dazu, aber nur bei Sessions mit Livestream.

| Modus | Vorwarnung | Startmeldung | Raum bei aufgezeichneten Sessions |
|---|---|---|---|
| Remote | ja | **ja** | nein |
| On Event | ja | nein | **ja** |
| Alle | ja | **ja** | **ja** |

Bei Sessions ohne Aufzeichnung und bei unklarem Status nennt die Meldung in jedem Modus den Raum.

## Vorschlag zur Umsetzung

| Meldung | Text | Tippen öffnet |
|---|---|---|
| Vorwarnung, Remote oder Alle, Stream vorhanden | „In 10 min: *Titel*“, bei „Alle“ mit Raum | Livestream |
| Vorwarnung, On Event | „In 10 min: *Titel* · *Raum*“ | Session-Details, dort auch der Stream |
| Vorwarnung ohne Stream | „In 10 min: *Titel* · *Raum*“ | Session-Details |
| Startmeldung | „Jetzt live: *Titel*“, bei „Alle“ mit Raum | Livestream |

- Vorlaufzeit: standardmäßig 10 Minuten, einstellbar von 0 bis 60. Bei 0 werden Vorwarnung und Startmeldung zu einer Meldung.
- Die Startmeldung ersetzt die Vorwarnung derselben Session, statt daneben zu stehen.
- Ein Schalter stellt alle Beginn-Meldungen ab, ohne Markierungen zu löschen.
- Eigene Ruhezeiten gibt es nicht. Ton und Stummschaltung richten sich nach den Systemeinstellungen.
- Ein Moduswechsel gilt sofort für alle noch ausstehenden Meldungen.
- Der Stream wird erst beim Antippen aufgelöst. Zuerst wird der Raum über `guid` gesucht, ersatzweise über die Stream-ID (`rooms[].stream.id` im Fahrplan = `stream` in `streams/v2.json`, z. B. `s1`), zuletzt über `schedulename`. Die Session-`guid` in `talks.current` bestätigt den Treffer. So führt eine alte Meldung nicht zu einem veralteten Link.
- Der Stream läuft im eigenen Player. Klappt HLS nicht, öffnet die App `https://streaming.media.ccc.de/<veranstaltung>/<raum>` im Browser.
- Hat eine Session `DO_NOT_RECORD`, bietet die App keinen Stream an, auch wenn der Raum einen hat.
- Vorwarnung und Startmeldung merken sich getrennt, für welche Startzeit sie schon gemeldet haben. Das verhindert doppelte Meldungen und erlaubt neue nach einer Verschiebung.

## Umsetzung (0.4.0)

- `ReminderPlanner::due` (src/core/notices) entscheidet: Vorwarnung bei `jetzt ∈ [Beginn − Vorlauf, Beginn)`, Startmeldung bei `jetzt ∈ [Beginn, Beginn + 10 min)`; danach kommt keine Startmeldung mehr. `reminded_for_utc` und `start_notified_for_utc` verhindern doppelte Meldungen und lassen nach einer Verschiebung neue zu.
- „Livestream vorhanden“ heißt: Der Raum hat im Fahrplan eine Stream-ID und die Session kein `DO_NOT_RECORD`. Der Stream wird erst beim Antippen gesucht.
- Text wie oben; „Jetzt: *Titel*“ mit Raum bei Vorlauf 0 ohne Stream bzw. im Modus On Event.
- Startmeldung und Vorwarnung derselben Session teilen sich eine Meldung im Benachrichtigungsbereich.
- Die Meldung kommt nur, solange die App läuft. Wie genau `BackgroundJob` im Ruhezustand weckt (2,5 Minuten, wenn in der nächsten Stunde etwas ansteht), ist auf dem Gerät noch zu messen.

## Befund 27.12.2026

Die Raum-`guid` stimmt in Fahrplan und `streams/v2.json` überein, zum Beispiel access `1f2ddfbc…`. `talks.current` enthält eine `guid`, nur bei Pausen nicht (`special: "pause"`). Übersetzte Streams (`isTranslated: true`) waren im Schnappschuss nicht zu sehen.

## Folgen

- Der Modus ist damit mehr als ein Filter. Der Umschalter braucht einen kurzen Hinweis, zum Beispiel „Remote: mit Meldung zum Start“.
- Sessions, die fast gleichzeitig beginnen, lösen mehrere Meldungen aus. Eine Warnung vor Überschneidungen ist nicht gewünscht.
- „Genau zum Beginn“ verlangt ein genaueres Wecken als die Vorwarnung, siehe [ADR-007](0007-zwei-paketvarianten-erinnerungen.md).
- Zeiten werden in UTC gespeichert und in der Zeitzone der Veranstaltung angezeigt. Weicht die Gerätezeit ab, erscheint ein Hinweis.
