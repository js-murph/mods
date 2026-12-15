"""Exercise build 25143593's native item paths without a save or running game."""

from pathlib import Path
import struct
import sys
import tempfile

from unicorn import Uc, UC_ARCH_X86, UC_MODE_64, UC_HOOK_CODE
from unicorn.x86_const import (UC_X86_REG_RAX, UC_X86_REG_RBX, UC_X86_REG_RCX,
                              UC_X86_REG_RDX, UC_X86_REG_RDI, UC_X86_REG_R8,
                              UC_X86_REG_RIP, UC_X86_REG_RSP)

from build import build


CAT, CHARACTER, INVENTORY = 0x1800000, 0x1802000, 0x1804000
SLOTS = CAT + 0x9B0
STACK = 0x18F0008


def exercise(path, modded):
    cpu = Uc(UC_ARCH_X86, UC_MODE_64)
    cpu.mem_map(0, 0x1900000)
    cpu.mem_write(0x1000, path.read_bytes()[0x400:0xE3DC00])
    cpu.mem_write(0x13C7560, struct.pack('<Q', INVENTORY))
    cpu.mem_write(CHARACTER + 0x88, struct.pack('<Q', CAT))
    storage = []

    def run(start, end, arg):
        cpu.reg_write(UC_X86_REG_RSP, STACK)
        cpu.reg_write(UC_X86_REG_RCX, arg)
        cpu.emu_start(start, end, count=50000)
        assert cpu.reg_read(UC_X86_REG_RIP) == end

    # Supply item metadata and an empty home storage map. The game's own
    # unequip, inventory routing and equipment copy functions still execute.
    def external(cpu, addr, size, data):
        rcx = cpu.reg_read(UC_X86_REG_RCX)
        rdx = cpu.reg_read(UC_X86_REG_RDX)
        r8 = cpu.reg_read(UC_X86_REG_R8)
        if addr == 0x2E26E0:
            assert rcx == INVENTORY + 0x78
            node = INVENTORY + 0x1000 + 0x100 * len(storage)
            storage.append(node + 0x18)
            cpu.mem_write(rdx, struct.pack('<Q', node))
            cpu.mem_write(node + 0x38, b'\x0f')
            cpu.mem_write(node + 0x58, b'\x0f')
            result = rdx
        elif addr == 0xDAB860:
            cpu.mem_write(rcx, bytes(cpu.mem_read(rdx, r8)))
            result = rcx
        elif addr == 0x2E0030:
            result = (rcx - SLOTS) // 0x60
        elif addr == 0x2DDFE0:
            result = int(cpu.mem_read(rcx + 8, 1) == b'Q')
        else:
            result = int(addr in (0x2DF760, 0x2DF0B0))
        cpu.reg_write(UC_X86_REG_RAX, result)

    for addr in (0x2E26E0, 0xDAB860, 0x2E0030, 0x2DDFE0, 0x2DF760,
                 0x2DF0B0, 0x2DD730, 0x2DDB70):
        cpu.mem_write(addr, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, external, begin=addr, end=addr)

    def equip(slot, wear, flags=0, name=b'A'):
        item = struct.pack('<Q16sQQ16sQQIIII4xI', 90 + slot, name, 1, 15,
                           b'aux', 3, 15, 7, 8, flags, 9, wear)
        cpu.mem_write(SLOTS + slot * 0x60, item)
        return item

    for wear in (0, 1, 2, 3, 4) if modded else (1,):
        equip(0, wear, 0x1800)
        cpu.reg_write(UC_X86_REG_RBX, SLOTS)
        run(0x2DF6B7, 0x2DF727, 0)
        assert cpu.mem_read(SLOTS + 0x5C, 4) == struct.pack('<I', wear if modded else 3)
        assert cpu.mem_read(SLOTS + 0x50, 4) == bytes(4)

    def finish():
        run(0xD2D40, 0xD2D6A, CAT)

    first = equip(0, 1)
    equip(1, 0, name=b'Q')
    equip(2, 1, flags=0x20)
    equip(3, 5)
    last = equip(4, 3)
    for dead, popped in [(0, 0), (0, 4), (1, 0)]:
        cpu.mem_write(CAT + 0x7AC, bytes([dead]))
        cpu.mem_write(CAT + 0xBFA, bytes([popped]))
        finish()
        assert not storage
        assert cpu.mem_read(SLOTS, 96) == first

    cpu.reg_write(UC_X86_REG_RDI, CHARACTER)
    run(0x116437, 0x11645C, 0)  # OnCorpsePop
    finish()
    finish()
    expected = [first[:-4] + struct.pack('<I', 3), last] if modded else []
    assert [cpu.mem_read(p, 96) for p in storage] == expected


if __name__ == '__main__':
    source = Path(sys.argv[1])
    with tempfile.TemporaryDirectory() as work:
        output = Path(work) / 'Body Wear & Test.exe'
        build(source, output)
        exercise(source, False)
        exercise(output, True)
