"""Make a separate Genetic Legacy executable for Steam build 25143593."""

import argparse
import hashlib
from pathlib import Path
import struct
import subprocess
import tempfile


RETAIL = '4127cd6a792ae528bca6f65a8873dd61789591937d87656c2b586a5e30eb77ea'
BODY_WEAR = '9e93fd52b126c952d748405d68089ab2809e8f70c913e68344c1ea8698e45e45'
SECTION = 0x1574000  # next page after .reloc
TEXT_DELTA = 0x1000 - 0x400


def compile_mod(work):
    src = Path(__file__).resolve().parent
    subprocess.run(['gcc', '-Os', '-Wall', '-Wextra', '-mabi=ms', '-mno-red-zone',
                    '-ffreestanding', '-fpie', '-fno-stack-protector', '-c',
                    src / 'legacy.c', src / 'hooks.s'], cwd=work, check=True)
    subprocess.run(['ld', '-T', src / 'layout.ld', f'-Ttext={SECTION:#x}',
                    'hooks.o', 'legacy.o', '-o', 'mod'], cwd=work, check=True)
    subprocess.run(['objcopy', '-O', 'binary', '-j', '.text', 'mod', 'code'],
                   cwd=work, check=True)
    symbols = subprocess.check_output(['nm', '-g', 'mod'], cwd=work, text=True)
    targets = {name: int(addr, 16) for addr, kind, name in
               (line.split() for line in symbols.splitlines()) if kind == 'T'}
    return (Path(work) / 'code').read_bytes(), targets


def build(source, output):
    image = bytearray(source.read_bytes())
    if hashlib.sha256(image).hexdigest() not in (RETAIL, BODY_WEAR):
        raise SystemExit('Expected Steam build 25143593, vanilla or with BodyWear only.')
    with tempfile.TemporaryDirectory() as work:
        code, targets = compile_mod(work)

    # The two supported images have identical PE headers. Add a read-only
    # executable section in the spare header slot, without moving game data.
    if not 0 < len(code) <= 4096:
        raise SystemExit('Unexpected section size.')
    raw = code.ljust((len(code) + 511) & ~511, b'\0')
    struct.pack_into('<8sIIIIIIHHI', image, 0x358, b'.legacy', len(code), SECTION,
                     len(raw), len(image), 0, 0, 0, 0, 0x60000020)
    struct.pack_into('<H', image, 0x13E, 8)  # NumberOfSections
    struct.pack_into('<I', image, 0x188, SECTION + 4096)  # SizeOfImage
    image.extend(raw)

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

    with output.open('xb') as file:
        file.write(image)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    build(args.source, args.output)
