"""Generate a SetLabels data mod from the installed Mewgenics archive."""

import argparse
import csv
import io
from pathlib import Path
import re


def resources(archive):
    with archive.open('rb') as file:
        def number(size):
            return int.from_bytes(file.read(size), 'little')

        # The GPAK directory precedes the concatenated, uncompressed files.
        entries = [(file.read(number(2)).decode(), number(4)) for _ in range(number(4))]
        for path, size in entries:
            if path in ('data/item_setbonuses.gon', 'data/text/combined.csv') or (
                    path.startswith('data/items/') and path.endswith('.gon')):
                yield path, file.read(size).decode('utf-8-sig')
            else:
                file.seek(size, 1)


def records(text):
    # Only direct properties count. Passives can mention sets too.
    depth = 0
    for line in re.sub(r'//[^\n]*|/\*.*?\*/', '', text, flags=re.S).splitlines():
        if not line.strip():
            continue
        if depth == 0:
            key = line.split('{')[0].strip()
            fields = {}
        elif depth == 1:
            parts = line.split(maxsplit=1)
            if len(parts) == 2 and parts[0] in ('name', 'desc', 'set', 'variant_of'):
                fields[parts[0]] = parts[1].strip(' \t"')
        depth += line.count('{') - line.count('}')
        if depth == 0:
            yield key, fields
    if depth:
        raise ValueError('Unbalanced GON definition')


def build(archive, output):
    data = dict(resources(archive))
    rows = csv.reader(io.StringIO(data.pop('data/text/combined.csv')))
    text = {row[0]: row for row in rows if len(row) > 1}
    names = {key: text[fields['name']][1].removesuffix(' Set Bonus!')
             for key, fields in records(data.pop('data/item_setbonuses.gon'))}
    items = {key: (path, fields) for path, source in data.items()
             for key, fields in records(source)}
    patches = {}
    labels = []
    for key, (path, fields) in items.items():
        # Variants without their own description inherit the patched parent.
        if 'desc' not in fields:
            continue
        parent = items[fields['variant_of']][1] if 'variant_of' in fields else {}
        sets = fields.get('set', parent.get('set'))
        # Rune of Perthro already explains that it counts for every set.
        if not sets or '*' in sets:
            continue
        ids = re.findall(r'\w+', sets)
        prefix = 'Set: ' if len(ids) == 1 else 'Sets: '
        label = prefix + ', '.join(names[item] for item in ids)

        # Some non-set items share a description with a set piece.
        row = text[fields['desc']].copy()
        row[0] = 'SETLABEL_' + key.upper()
        row[1] = '\n'.join(filter(None, [row[1], f'[s:.85][b]{label}[/b][/s]']))
        labels.append(row)
        patches.setdefault(path, []).append(f'{key}.merge {{ desc.overwrite "{row[0]}" }}\n')

    output.mkdir()
    (output / 'data/items').mkdir(parents=True)
    (output / 'data/text').mkdir()
    for path, lines in patches.items():
        (output / (path + '.patch')).write_text(''.join(lines), encoding='utf-8')
    with (output / 'data/text/combined.csv.append').open('w', encoding='utf-8', newline='') as file:
        csv.writer(file).writerows(labels)
    print(f'Added {len(labels)} descriptions across {len(patches)} item files.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('archive', type=Path)
    args = parser.parse_args()
    build(args.archive, Path('SetLabels'))
