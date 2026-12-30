---
status: angenommen
---

# ADR-016: Englisch als Quellsprache, Sprache der App einstellbar, Übersetzungen per Pull Request

**Status:** Angenommen (1.1.0).

## Kontext

Bis 1.0 standen alle Texte der Oberfläche auf Deutsch im Code, Übersetzungen gab es nicht. Gewünscht sind eine englische Fassung, eine Sprachwahl in den Einstellungen und Übersetzungen von anderen Nutzern.

- Übersetzer arbeiten üblicherweise von englischen Quelltexten aus; Qt Linguist zeigt den Quelltext als Vorlage.
- libsailfishapp lädt beim Start von selbst `/usr/share/<app>/translations/<app>-<sprache>.qm` nach der Systemsprache (`sailfishapp_priv.cpp`, `configureApp`). Den Übersetzer gibt es nicht heraus, er lässt sich nicht wieder entfernen.
- `QQmlEngine::retranslate()` gibt es erst ab Qt 5.10, auf dem Gerät läuft Qt 5.6.
- Gewünscht ist kein Übersetzungsdienst (Weblate o. ä.), sondern Beiträge per Pull Request. Codeberg Translate scheidet ohnehin aus (Nutzungsbedingungen, siehe Entwurf).

## Entscheidung

- **Quelltexte Englisch** in `qsTr()` bzw. `QCoreApplication::translate()`. Deutsch ist eine Übersetzung (`translations/harbour-chaosfish-de.ts`) und muss vollständig sein. `harbour-chaosfish-en.ts` enthält nur die englischen Pluralformen (`%n session(s)`).
- **Kontexte:** QML-Dateiname bzw. Klassenname; Meldungen `Notices`, Watchlist-Bereiche `Watchlist`, Einlesefehler `Exchange`, Name der Standardliste `BookmarkStore`. Technische Parser-Fehler bleiben unübersetzt auf Englisch.
- **Eigener Ordner `i18n`** statt `translations` unter `/usr/share/harbour-chaosfish/`, damit libsailfishapp nichts selbst lädt. Sonst fiele bei der Einstellung „English“ alles ohne eigenen Eintrag auf die Übersetzung der Systemsprache zurück.
- **Einstellung „Sprache der App“** (`settings.ini`, Schlüssel `language`): leer = Systemsprache, sonst ein Sprachcode. Die Auswahl listet alle installierten `.qm`-Dateien; eine neue Übersetzung braucht keine Codeänderung. `main.cpp` lädt die Sprache vor der Datenbank und vor QML. Bei ausdrücklicher Wahl stellt `QLocale::setDefault` auch Datums- und Zahlenformate um.
- **Wechsel ab dem nächsten Start**, die Einstellungsseite sagt das dazu.
- **Beiträge** per Pull Request mit Qt Linguist, beschrieben in `CONTRIBUTING.md`. `scripts/update-translations.sh` aktualisiert alle `.ts` ohne Zeilennummern (kleinere Diffs). Die CI prüft, dass die `.ts` zum Code passen und Deutsch vollständig ist.
- `lrelease -nounfinished` beim Bauen: Lücken in einer Übersetzung zeigen den englischen Text.

## Verworfen

- **Deutsch als Quellsprache behalten:** schneller, aber neue Übersetzer sähen deutsche Vorlagen.
- **Text-IDs (`qsTrId`):** noch mehr Umbau, kein Vorteil für Beiträge per Pull Request.
- **Sprachwechsel ohne Neustart** durch Neuaufbau von Engine und Seiten: aufwendig und fehleranfällig (offene Seiten, Player, Meldungen) für einen seltenen Vorgang.
- **Weblate:** auf Wunsch vorerst nicht; ließe sich später ergänzen, das `.ts`-Format passt.

## Folgen

- Neue Texte im Code immer auf Englisch schreiben, danach `scripts/update-translations.sh` laufen lassen und die deutsche Übersetzung eintragen, sonst schlägt die CI fehl.
- Tests vergleichen die englischen Quelltexte (ohne Übersetzer).
- Die Standardliste heißt bei neuen Installationen und bei der Umstellung auf Listen nach der eingestellten Sprache („Meine Watchlist“ bzw. „My watchlist“); bestehende Namen bleiben.
- Das Glossar nennt zu jedem Begriff den englischen UI-Begriff.
