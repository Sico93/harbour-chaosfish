#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Prüft RPMs mit dem Harbour-Validator von Jolla (dieselben Regeln wie beim Hochladen).
# Aufruf: harbour-check.sh <rpm>...   (Ubuntu-Runner, braucht sudo für apt)
#
# Der Validator ist auf einen Commit festgelegt, damit ein Build nicht von heute auf morgen
# an geänderten Listen scheitert. Neuere Regeln: Commit unten anheben.
set -euo pipefail

VALIDATOR_REPO=https://github.com/sailfishos/sdk-harbour-rpmvalidator.git
VALIDATOR_COMMIT=f4f085718c419cae10a1102f9e6b9894fcc25f29   # 12.11.2026

[ $# -gt 0 ] || { echo "Aufruf: $0 <rpm>..." >&2; exit 2; }

# binutils-multiarch: objdump muss auch aarch64- und armv7hl-Binaries lesen
sudo apt-get update -qq
sudo apt-get install -y --no-install-recommends rpm cpio file binutils-multiarch > /dev/null

dir="${RUNNER_TEMP:-/tmp}/rpmvalidator"
rm -rf "$dir"
git init -q "$dir"
git -C "$dir" fetch -q --depth 1 "$VALIDATOR_REPO" "$VALIDATOR_COMMIT"
git -C "$dir" checkout -q FETCH_HEAD

rc=0
for arg in "$@"; do
    rpm=$(readlink -f "$arg")   # absolut, bevor das Unterverzeichnis gewechselt wird
    # Ohne lesbares objdump bliebe die Bibliotheksprüfung stumm leer und bestünde immer.
    tmp=$(mktemp -d)
    (cd "$tmp" && rpm2cpio "$rpm" | cpio --quiet -idm)
    # Ausgabe erst ganz lesen: grep -q bräche die Pipe ab, objdump endete mit SIGPIPE (pipefail)
    headers=$(objdump -x "$tmp/usr/bin/harbour-chaosfish" 2> /dev/null || true)
    if ! printf '%s\n' "$headers" | grep NEEDED > /dev/null; then
        echo "::error::objdump kann $rpm nicht lesen, Bibliotheksprüfung wäre wirkungslos"
        rc=1
    fi
    rm -rf "$tmp"

    echo "::group::Harbour-Validator: $(basename "$rpm")"
    if bash "$dir/rpmvalidation.sh" --no-color "$rpm"; then
        echo "::endgroup::"
    else
        echo "::endgroup::"
        echo "::error::Harbour-Validator: $(basename "$rpm") abgelehnt (Ausgabe in der Gruppe darüber)"
        rc=1
    fi
done
exit $rc
