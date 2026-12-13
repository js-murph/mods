"""Build a separate BodyWear executable from a retail copy of Mewgenics."""

import argparse
import hashlib
from pathlib import Path
import struct
import subprocess
import tempfile


RETAIL = '4127cd6a792ae528bca6f65a8873dd61789591937d87656c2b586a5e30eb77ea'
TEXT_DELTA = 0x1000 - 0x400  # .text virtual address minus file offset
FINALIZE = 0x0D2D65
WEAR = 0x2DF6B7
RESUME = 0x2DF720


def build(source, output):
    image = bytearray(source.read_bytes())
    if hashlib.sha256(image).hexdigest() != RETAIL:
        raise SystemExit('Expected unmodified Steam build 25143593. No output written.')

    with tempfile.TemporaryDirectory() as work:
        asm = Path(__file__).resolve().with_name('wear.s')
        subprocess.run(['as', '--64', asm, '-o', 'wear.o'], cwd=work, check=True)
        subprocess.run(['ld', '-e', '0', f'-Ttext={WEAR:#x}', 'wear.o', '-o', 'wear'],
                       cwd=work, check=True)
        subprocess.run(['objcopy', '-O', 'binary', '-j', '.text', 'wear', 'wear.bin'],
                       cwd=work, check=True)
        code = (Path(work) / 'wear.bin').read_bytes()

    # Recovery starts after the short jump over the retired wear logic.
    if len(code) != RESUME - WEAR or code[:2] != bytes([0xEB, len(code) - 2]):
        raise SystemExit('Unexpected assembly layout. No output written.')
    image[WEAR - TEXT_DELTA:RESUME - TEXT_DELTA] = code
    struct.pack_into('<Bi', image, FINALIZE - TEXT_DELTA, 0xE9, WEAR + 2 - (FINALIZE + 5))

    with output.open('xb') as file:
        file.write(image)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    build(args.source, args.output)
