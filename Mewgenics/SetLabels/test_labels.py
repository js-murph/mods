"""Check the generated overlay against an installed resources.gpak."""

import csv
from pathlib import Path
import re
import sys
import tempfile

from build import build


with tempfile.TemporaryDirectory() as work:
    mod = Path(work) / 'Set Labels & test'
    build(Path(sys.argv[1]), mod)
    with (mod / 'data/text/combined.csv.append').open(encoding='utf-8', newline='') as file:
        rows = list(csv.reader(file))
    labels = {row[0]: row[1] for row in rows}
    items = {}
    for patch in (mod / 'data/items').glob('*.gon.patch'):
        for line in patch.read_text().splitlines():
            item, key = re.fullmatch(r'(\w+)\.merge \{ desc\.overwrite "(\w+)" \}', line).groups()
            items[item] = labels[key]

    assert len(items) == len(labels) == len(rows)
    assert items['ScrapHat'].startswith('[s:.85][b]Set: Scrap[/b]')
    assert 'Sets: Barbed, Butcher' in items['MeatHook']
    assert 'Sets: Cleric, Cardboard, Paper' in items['PrayerCard']
    assert '[img:divineshield]' in items['PrayerCard'].split('\n')[0]
    assert 'Set: Radioactive' in items['IrradiatedObject_Burn']
    assert 'ButcherHook_Temporary' not in items  # shares MeatHook's description
    assert 'RuneofPerthro' not in items
    assert 'GlassShard' not in items
