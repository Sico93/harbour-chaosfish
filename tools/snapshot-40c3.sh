#!/bin/sh
# Legt Schnappschüsse von schedule.v2.json und streams/v2.json als Testdaten ab (ADR-008).
# Gedacht für wiederholte Läufe während des 40C3 (bis 30.12.2026), z. B. alle 2 Stunden per cron.
set -eu
dir="$(cd "$(dirname "$0")/.." && pwd)/tests/data/40c3"
ts="$(date -u +%Y%m%dT%H%MZ)"
mkdir -p "$dir"
curl -fsS --compressed -D "$dir/hdr-schedule.v2.json-$ts.txt" \
  https://fahrplan.events.ccc.de/congress/2026/schedules/schedule.v2.json | gzip -9 > "$dir/schedule.v2.json-$ts.gz"
curl -fsS --compressed https://streaming.media.ccc.de/streams/v2.json | gzip -9 > "$dir/streams-v2-$ts.json.gz"
echo "gespeichert: $ts"
