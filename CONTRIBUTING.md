# Contributing to Chaosfish

Thanks for your interest! Bug reports and ideas are welcome as [GitHub issues](https://github.com/Sico93/harbour-chaosfish/issues). This page explains how to contribute a translation.

## Translations

Chaosfish uses Qt Linguist files (`.ts`) in the folder [`translations/`](translations). The texts in the source code are English; every other language is a translation, one file per language:

| File | Language |
|---|---|
| `harbour-chaosfish-de.ts` | German (complete, maintained by the author) |
| `harbour-chaosfish-en.ts` | English plural forms only (`%n session(s)`); everything else comes from the source code |
| `harbour-chaosfish-xx.ts` | your language, `xx` is the language code (`fr`, `nl`, `pt_BR`, …) |

A new language shows up in Settings → *App language* automatically once its file is in the app. Missing entries fall back to English.

### Start a new language

You need git and Qt Linguist (Qt 5). On Linux it is usually in a package like `qttools5-dev-tools` or `qt5-linguist`, on macOS in Homebrew `qt@5`.

```sh
git clone https://github.com/<you>/harbour-chaosfish.git   # your fork
cd harbour-chaosfish
./scripts/update-translations.sh fr                         # creates translations/harbour-chaosfish-fr.ts
linguist translations/harbour-chaosfish-fr.ts
```

Without a Qt installation you can also copy `translations/harbour-chaosfish-de.ts` to `harbour-chaosfish-xx.ts`, change `language="de"` to your code in the second line, and replace the texts in the `<translation>` elements with any text editor. Remove the German ones you do not translate, so they show up in English.

### Update an existing language

```sh
./scripts/update-translations.sh      # adds new texts from the source code to all .ts files
linguist translations/harbour-chaosfish-xx.ts
```

In Linguist, new or changed entries are marked as unfinished. Mark an entry as done (Ctrl+Enter) when you are happy with it; only finished entries are used in the app.

### Things to keep in mind

- **Placeholders:** keep `%1`, `%2` and `%n`. You may change their order (`%2 … %1`).
- **Plurals:** texts with `%n` have one form per plural form of your language. Linguist shows a field for each.
- **Length:** the app runs on phones in portrait. Short texts are better, especially in menus and buttons.
- **Formatting:** some texts contain HTML links (`<a href="…">`); keep the tags and the addresses.
- **Names stay as they are:** Chaosfish, media.ccc.de, C3VOC, CCC, the room and track names, and the modes *Remote* and *On Event*.
- **Context:** the context name (shown above each group in Linguist) is the page of the app, e.g. `SettingsPage`, `WatchlistPage`. `Notices` are the system notifications.

### Terms

Please use one word for each of these terms throughout:

| English | Meaning |
|---|---|
| session | one entry in the schedule: talk, workshop, self-organized session, concert |
| schedule | the timetable of the event |
| event | the conference, e.g. 40C3 |
| day | a congress day |
| room, track | as in the schedule |
| matrix | the grid view of all rooms and times |
| watchlist | everything the user has put on any of their lists |
| list, default list | a user's own list of sessions; the star adds to the default list |
| recording | a published video on media.ccc.de |
| livestream | the live video from a room |
| progress, watched | how far a recording was watched; "watched" when finished |
| reminder | notification before a session starts |
| backup, import | file with all lists and progress; reading such a file |
| mode: All, Remote, On Event | which sessions are shown: all, the recorded ones (watching from home), the not recorded ones (on site) |

The German file uses the terms from [`GLOSSARY.md`](GLOSSARY.md).

### Send it

Commit only the `.ts` file of your language and open a pull request. You do not need to build the app; the CI checks the files and builds the packages. Please mention whether you tried the translation on a device.

Translations are licensed like the app, GPL-3.0-or-later.

## Code

See [`CLAUDE.md`](CLAUDE.md) for the platform limits (Qt 5.6, Harbour rules) and how to build and test. Write new user-visible texts in English inside `qsTr()` and run `./scripts/update-translations.sh`; the German translation must stay complete, otherwise the CI fails.
