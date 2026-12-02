"""Phase 359: CD <-> floppy code correspondence helpers (Capstone; development research only).

A correspondence found here is an anchor for identical instruction structure, never proof of identical callers,
data, reachability or gameplay: verify each use against the original readers.

* skeleton(): (mnemonic, opcode/ModRM bytes) with displacement and immediate fields zeroed; these hold DS offsets,
  near targets and relocated segments, which differ between the editions.
* counterparts(): offsets in another image whose skeleton matches.
* dispatcher(): the event interpreter's opcode dispatch (`mov al,[es:bx+di+5]; cbw; dec ax; mov bx,ax;
  cmp bx,N; jbe; jmp default; shl bx,1; jmp cs:[bx+table]`), the shape of CD 3159C.
"""
import re
import struct

import capstone

from formats import ANALYSIS_BASE

_MD = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_16)
_MD.detail = True
DISPATCH = re.compile(rb'\x26\x8a\x41\x05\x98\x48\x8b\xd8\x83\xfb(.)\x76\x03\xe9(..)\xd1\xe3\x2e\xff\xa7(..)', re.S)


def skeleton(img, at, count):
    out = []
    for ins in _MD.disasm(img[at:at + count * 8], at):
        b = bytearray(ins.bytes)
        for off, size in ((ins.disp_offset, ins.disp_size), (ins.imm_offset, ins.imm_size)):
            for k in range(off, min(len(b), off + size) if off else 0):
                b[k] = 0
        out.append((ins.mnemonic, bytes(b)))
        if len(out) == count:
            break
    return out


def counterparts(src, at, dst, count=20):
    """dst image offsets whose `count`-instruction skeleton equals src's at AT (candidates share the first two bytes)."""
    want = skeleton(src, at, count)
    head = src[at:at + 2]
    return [i for i in range(len(dst) - 8) if dst[i:i + 2] == head and skeleton(dst, i, count) == want]


def dispatcher(mz):
    """[{'at', 'operations', 'segment', 'table', 'default', 'handlers'}] (analysis addresses) of every dispatch."""
    rows = []
    for m in DISPATCH.finditer(mz.img):
        at = m.start() + 8
        limit = m.group(1)[0]
        table = struct.unpack('<H', m.group(3))[0]
        seg = mz.segment_of(at)
        default = at + 5 + 3 + struct.unpack('<h', m.group(2))[0]
        handlers = [seg * 16 + struct.unpack_from('<H', mz.img, seg * 16 + table + 2 * i)[0] + ANALYSIS_BASE
                    for i in range(limit + 1)]
        rows.append({'at': at + ANALYSIS_BASE, 'operations': limit + 1, 'segment': seg,
                     'table': seg * 16 + table + ANALYSIS_BASE, 'default': default + ANALYSIS_BASE, 'handlers': handlers})
    return rows
