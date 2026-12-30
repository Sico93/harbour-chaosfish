#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Updates all translation files in translations/ from the source code (ADR-016).
# New languages: ./scripts/update-translations.sh xx   (creates translations/harbour-chaosfish-xx.ts)
# lupdate from Qt 5 is needed; set LUPDATE if it is not on the PATH.
set -euo pipefail
cd "$(dirname "$0")/.."

LUPDATE=${LUPDATE:-}
if [ -z "$LUPDATE" ]; then
    for c in lupdate-qt5 /usr/lib/qt5/bin/lupdate /opt/homebrew/opt/qt@5/bin/lupdate lupdate; do
        if command -v "$c" > /dev/null 2>&1; then LUPDATE=$c; break; fi
    done
fi
[ -n "$LUPDATE" ] || { echo "lupdate (Qt 5) not found, set LUPDATE=/path/to/lupdate" >&2; exit 1; }

files=(translations/harbour-chaosfish-*.ts)
for lang in "$@"; do
    case "$lang" in
        *[!a-zA-Z_]*|"") echo "invalid language code: $lang" >&2; exit 1 ;;
    esac
    files+=("translations/harbour-chaosfish-$lang.ts")
done

# Without line numbers: smaller diffs for pull requests
"$LUPDATE" -locations none -no-obsolete -source-language en qml src -ts "${files[@]}"
