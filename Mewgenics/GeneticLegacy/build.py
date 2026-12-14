"""Build Genetic Legacy and/or Recommended Class for Steam 25143593."""

import argparse
import hashlib
from pathlib import Path
import struct
import subprocess
import tempfile

from PIL import Image, ImageDraw, ImageFont


SUPPORTED = {
    '4127cd6a792ae528bca6f65a8873dd61789591937d87656c2b586a5e30eb77ea',  # retail
    '9e93fd52b126c952d748405d68089ab2809e8f70c913e68344c1ea8698e45e45',  # BodyWear
}
TEXT_DELTA = 0x1000 - 0x400


def font_atlas(work):
    path = subprocess.check_output(['fc-match', '-f', '%{file}', 'DejaVu Sans:Bold'], text=True)
    font = ImageFont.truetype(path, 20, layout_engine=ImageFont.Layout.BASIC)
    atlas = Image.new('L', (28, 28 * 256))
    draw = ImageDraw.Draw(atlas)
    widths = bytearray(256)
    for code in range(32, 256):
        widths[code] = round(font.getlength(chr(code)))
        draw.text((1, code * 28 + 1), chr(code), font=font, fill=255)
    (work / 'font.bin').write_bytes(widths + atlas.tobytes())


def compile_mod(work, start, house, collars):
    src = Path(__file__).resolve().parent
    font_atlas(work)
    subprocess.run(['gcc', '-Os', '-Wall', '-Wextra', '-Werror', '-mabi=ms', '-mno-red-zone',
                    '-ffreestanding', '-fpie', '-fno-stack-protector', '-fno-strict-aliasing',
                    '-ffunction-sections', '-fdata-sections', '-c', src / 'overlay.c',
                    src / 'font.s', src / 'legacy.c', src / 'hooks.s'], cwd=work, check=True)
    roots = ['present']
    if house:
        roots.extend(['update_house', 'events', 'kitten_hook'])
    if collars:
        roots.append('update_collars')
    subprocess.run(['ld', '-T', src / 'layout.ld', f'-Ttext={start:#x}', '--gc-sections',
                    *['-u' + name for name in roots], 'overlay.o', 'font.o',
                    'legacy.o', 'hooks.o', '-o', 'mod'],
                   cwd=work, check=True)
    subprocess.run(['objcopy', '-O', 'binary', '-j', '.text', 'mod', 'code'], cwd=work, check=True)
    symbols = subprocess.check_output(['nm', '-g', 'mod'], cwd=work, text=True)
    return (work / 'code').read_bytes(), {name: int(addr, 16) for addr, _, name in
                                          (line.split() for line in symbols.splitlines())}


def install_legacy(image, targets):
    for site, name in [(0xA8FA0, 'kitten_hook'), (0xAA4CE, 'chance_hook'),
                       (0xAA4FB, 'special_hook'), (0xAACB3, 'stray_hook')]:
        struct.pack_into('<Bi', image, site - TEXT_DELTA, 0xE9, targets[name] - site - 5)

    # Only change CatInfo's display decisions. Keep real progression flags
    # intact for NPC rewards and saves opened without the mod.
    for site in (0xEBFC4, 0xEC05A, 0xEC0F2, 0xEC18A, 0xEC218, 0xEC2AF):
        image[site - TEXT_DELTA:site - TEXT_DELTA + 3] = b'\xb3\x01\x90'  # bl = true
    for site in (0xEB79C, 0xEB884):  # enable the tags and ancestry buttons
        image[site - TEXT_DELTA:site - TEXT_DELTA + 2] = b'\x90\x90'
    offset = 0xE2DF6 - TEXT_DELTA
    image[offset:offset + 4] = b'\x31\xf6\xff\xc6'  # separate base stat numbers
    for site in (0x9b8413, 0x9b87ca):
        struct.pack_into('<Bi', image, site - TEXT_DELTA, 0xe8, targets['events'] - site - 5)


def build(source, output, house=True, collars=False):
    image = bytearray(source.read_bytes())
    if hashlib.sha256(image).hexdigest() not in SUPPORTED:
        raise SystemExit('Expected Steam 25143593, vanilla or with BodyWear only.')
    count, = struct.unpack_from('<H', image, 0x13e)
    start, = struct.unpack_from('<I', image, 0x188)
    with tempfile.TemporaryDirectory() as work:
        code, sym = compile_mod(Path(work), start, house, collars)

    # The supported images have two unused section headers. Keep mutable state
    # in zero-initialized pages separate from the code and glyphs.
    header = 0x240 + 40 * count
    raw = code.ljust((len(code) + 511) & ~511, b'\0')
    struct.pack_into('<8sIIIIIIHHI', image, header, b'.helpers', len(code), start,
                     len(raw), len(image), 0, 0, 0, 0, 0x60000020)
    state = sym['state_start']
    struct.pack_into('<8sIIIIIIHHI', image, header + 40, b'.roster', sym['state_end'] - state,
                     state, 0, 0, 0, 0, 0, 0, 0xc0000080)
    struct.pack_into('<H', image, 0x13e, count + 2)
    struct.pack_into('<I', image, 0x188, sym['state_end'])
    image.extend(raw)

    # Existing update slots already have image-base relocations.
    for site, name in [(0xf10498, 'update_house'), (0xf16628, 'update_collars')]:
        if name in sym:
            struct.pack_into('<Q', image, site - 0x1400, 0x140000000 + sym[name])
    if house:
        install_legacy(image, sym)
    site = 0xc8b4af
    struct.pack_into('<BiB', image, site - 0xc00, 0xe8, sym['present'] - site - 5, 0x90)
    with output.open('xb') as file:
        file.write(image)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('output', type=Path)
    options = parser.add_mutually_exclusive_group()
    options.add_argument('--with-collars', action='store_true')
    options.add_argument('--collars-only', action='store_true')
    args = parser.parse_args()
    build(args.source, args.output, not args.collars_only, args.with_collars or args.collars_only)
