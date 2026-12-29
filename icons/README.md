# App-Symbol

| Datei | Zweck |
|---|---|
| `{86x86,108x108,128x128,172x172}/harbour-chaosfish.png` | installiert `CMakeLists.txt` nach `share/icons/hicolor/*/apps` |
| `harbour-chaosfish.svg` | Quelle, viewBox 0 0 86 86, wird nicht installiert |
| `LICENSE.md` | Lizenz und Namensnennung, bleibt beim Symbol |

`CMakeLists.txt`, `.desktop` und `%files` im Spec passen bereits, dort ist nichts zu ändern.

## Namensnennung (CC BY-SA 4.0 verlangt sie), erledigt in 1.0.0

- [x] `qml/pages/AboutPage.qml`, im Abschnitt „Quellen“ ergänzen, mit Links auf
      https://blinry.org/voctocat/ und https://creativecommons.org/licenses/by-sa/4.0/:
      „App-Symbol: basiert auf „Voctocat“ von blinry, verändert, CC BY-SA 4.0“
- [x] `README.md`, Abschnitt „Lizenz“: Symbol unter CC BY-SA 4.0, Verweis auf `icons/LICENSE.md`
- [x] `rpm/harbour-chaosfish.spec`: `License: GPLv3 and CC-BY-SA`
- [x] `c3media-app-entwurf.md`, Hinweis zur Voctocat (cccTV, NC): geklärt, siehe `icons/LICENSE.md`
- [x] `CHANGELOG.md`: neues App-Symbol beim nächsten Release

## PNGs neu erzeugen

Im Ordner `icons/`, mit CairoSVG (`pip install cairosvg`):

```sh
for s in 86 108 128 172; do
  cairosvg harbour-chaosfish.svg -W $s -H $s --output-width $s --output-height $s -o ${s}x${s}/harbour-chaosfish.png
done
```
