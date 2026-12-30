#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# CI check (ADR-016): compares the committed .ts files with a fresh lupdate run by
# (context, source) pairs instead of bytes, so formatting differences between lupdate
# versions do not matter. The German file must be complete.
# Usage: check-translations.py <committed-dir> <updated-dir>
import sys
import xml.etree.ElementTree as ET
from pathlib import Path


def entries(path):
    out = {}
    for ctx in ET.parse(path).getroot().findall('context'):
        name = ctx.findtext('name')
        for m in ctx.findall('message'):
            tr = m.find('translation')
            out[(name, m.findtext('source'))] = tr is not None and tr.get('type') == 'unfinished'
    return out


committed, updated = Path(sys.argv[1]), Path(sys.argv[2])
ok = True
for ts in sorted(updated.glob('harbour-chaosfish-*.ts')):
    old, new = entries(committed / ts.name), entries(ts)
    added, removed = sorted(set(new) - set(old)), sorted(set(old) - set(new))
    if added or removed:
        ok = False
        print(f'::error::{ts.name} does not match the source code: run scripts/update-translations.sh and commit')
        for c, s in added[:20]:
            print(f'  new:     [{c}] {s}')
        for c, s in removed[:20]:
            print(f'  removed: [{c}] {s}')
    if ts.name == 'harbour-chaosfish-de.ts':
        missing = [k for k, unfinished in new.items() if unfinished]
        if missing:
            ok = False
            print(f'::error::{ts.name}: {len(missing)} untranslated entries')
            for c, s in missing[:20]:
                print(f'  [{c}] {s}')
sys.exit(0 if ok else 1)
