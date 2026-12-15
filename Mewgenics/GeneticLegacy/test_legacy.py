"""Run the patched game instructions with synthetic parents and Tink history."""

import csv
from pathlib import Path
import re
import struct
import sys
import tempfile

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_64
from unicorn.x86_const import (UC_X86_REG_R12, UC_X86_REG_R13, UC_X86_REG_RBP,
                              UC_X86_REG_RDI, UC_X86_REG_RIP, UC_X86_REG_RSP,
                              UC_X86_REG_XMM9, UC_X86_REG_XMM13, UC_X86_REG_XMM14)

from build import build


def check_rewards():
    data = Path(__file__).with_name('data')
    rewards = (data / 'npc_favor_unlocks.gon.patch').read_text()
    script = (data / 'npc_scripts/tink_progression.gon.patch').read_text()
    with (data / 'text/combined.csv.append').open() as file:
        labels = {row[0]: row[1] for row in csv.reader(file)}
    tiers = re.findall(r'(tink_\w+) \{ favor (\d+) (.*?) \}', rewards)
    assert len(tiers) == 10 and 'TinksBow' in tiers[0][2]
    assert 'coins 25 repeat infinite' in tiers[-1][2]
    donations = int(tiers[0][1])
    for cap, (key, cost, reward) in enumerate(tiers[1:-1], 8):
        donations += int(cost)
        assert donations == (cap - 7) * 10 + 1
        assert f'"LEGACY_{cap}"' in reward and f'up to {cap}.' in labels[f'LEGACY_{cap}']
        assert re.search(rf'{key}(?:\.overwrite)? {{ dialog LEGACY_{cap} get npc_reward }}', script)


def exercise(exe):
    pe = pefile.PE(str(exe), fast_load=True)
    cpu = Uc(UC_ARCH_X86, UC_MODE_64)
    cpu.mem_map(0, 0x1900000)
    cpu.mem_write(0, pe.get_memory_mapped_image())
    session, progress, stack = 0x1600000, 0x1610000, 0x1800000
    a, b, child = 0x1700000, 0x1710000, 0x1720000
    base = 0x6F0
    cpu.mem_write(0x13DAC30, struct.pack('<Q', session))
    cpu.mem_write(session + 0x5A8, struct.pack('<Q', progress))
    cpu.mem_write(0x58, struct.pack('<Q', 0x1620000))
    cpu.mem_write(0x1620000, struct.pack('<Q', 0x1630000))

    def run(start, end):
        cpu.reg_write(UC_X86_REG_RSP, stack)
        cpu.emu_start(start, end, count=10000)
        assert cpu.reg_read(UC_X86_REG_RIP) == end
        assert cpu.reg_read(UC_X86_REG_RSP) == stack

    def claims(count):
        cpu.mem_write(progress + 0x138, struct.pack('<QQ', 0x1640000, 0x1640000 + count * 40))

    def kitten(value, left, right, injury=0, roll=0):
        # With zero weight on the second parent, vanilla selects the first.
        # The next xoshiro draw is controlled by the sum of words 0 and 3.
        cpu.mem_write(0x1630178, struct.pack('<4Q', int(roll * 2**64 / 100), 0, 0, 0))
        cpu.reg_write(UC_X86_REG_XMM9, 0x3FF0000000000000)
        cpu.reg_write(UC_X86_REG_XMM13, 0)
        cpu.reg_write(UC_X86_REG_XMM14, 0)
        cpu.reg_write(UC_X86_REG_R12, a)
        cpu.reg_write(UC_X86_REG_R13, b)
        cpu.reg_write(UC_X86_REG_RDI, child)
        cpu.mem_write(a + base, struct.pack('<21i', *([value] * 7 + [left] * 7 + [injury] * 7)))
        cpu.mem_write(b + base, struct.pack('<21i', *([3] * 7 + [right] * 7 + [0] * 7)))
        run(0xA8E65, 0xA8FA8)
        return struct.unpack('<7i', cpu.mem_read(child + base, 28))

    def stray(special=False):
        cpu.reg_write(UC_X86_REG_RBP, stack + 0x100)
        cpu.reg_write(UC_X86_REG_R12, child)
        run(0xAA4CE, 0xAA4D3)
        if special:
            run(0xAA4FB, 0xAA502)
        cpu.mem_write(child + base, struct.pack('<7i', 4, 6, 3, 6, 4, 5, 5))
        cpu.mem_write(stack + 0x1F8, bytes(4))  # neutral Appeal
        run(0xAAC8F, 0xAACB8)
        return struct.unpack('<7i', cpu.mem_read(child + base, 28))

    for count, cap in enumerate([7, 7, 8, 9, 10, 11, 12, 13, 14, 15]):
        claims(count)
        assert kitten(cap, 50, 50) == (cap,) * 7
        assert kitten(cap - 1, 50, 50) == (cap,) * 7
        assert kitten(cap, 0, 0) == (cap,) * 7
        ordinary = stray()
        assert stray(True) == (4, 6, 3, 6, 4, 5, 5)
        if cap == 7:
            assert max(ordinary) == 6
        else:
            assert ordinary.count((cap // 2) + 3) == (1 if cap % 2 == 0 else 2)
    assert kitten(3, -30, -30) == (3,) * 7
    assert kitten(8, 6, 4, roll=44.9)[0] == 9
    assert kitten(8, 6, 4, roll=45.1)[0] == 8
    assert kitten(6, 0, 4, roll=24.9)[0] == 7
    assert kitten(6, 0, 4, roll=25.1)[0] == 6
    assert kitten(7, 0, 0, injury=-4, roll=4.9)[0] == 6
    assert kitten(7, 0, 0, injury=-4, roll=5.1)[0] == 7


if __name__ == '__main__':
    check_rewards()
    with tempfile.TemporaryDirectory() as work:
        output = Path(work) / 'Genetic Legacy & test.exe'
        build(Path(sys.argv[1]), output)
        exercise(output)
