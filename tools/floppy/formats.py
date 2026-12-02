"""Phase 359: floppy-edition research formats (pure Python, standard library only; development tooling).

Readers for the inputs the floppy-compatibility research compares, written to fail loudly on malformed data:

* DOS MZ programs: header, unrelocated load image, relocation list and mask, a relocated copy for a load segment,
  and the Borland per-module code segments named by relocated far calls.
* CC archives (the format src/core/resources.c reads): the encrypted eight-byte directory, the 16-bit name hash,
  asset members (XOR 35h) and the initial-state template that src/game/game_pairs.c's cur_create builds.
* Map event streams: length-prefixed records (src/events/event_records.c).

Address convention (as for the CD, AGENTS.md section 2): "analysis address" = 10000h + unrelocated image offset (the
Phase 15 placement, load segment 1000h). The floppy XEEN.DAT's file offset is its own header size (5430h) plus the
image offset; the CD rule analysis - A940h does not apply to it.
"""
import hashlib
import os
import struct
from pathlib import Path

ANALYSIS_BASE = 0x10000
# Phase 378 (owner): the supplied floppy files (archives, genuine save pair, XEEN.CFG) are read from the repository's
# git-ignored floppy/ folder, read-only; XEEN_FLOPPY_DIR overrides it (the tools' missing-input tests).
FLOPPY_DIR = Path(os.environ.get('XEEN_FLOPPY_DIR', Path(__file__).resolve().parents[2] / 'floppy'))


class FormatError(ValueError):
    pass


def sha256(data):
    return hashlib.sha256(data).hexdigest()


# ---------------------------------------------------------------- MZ

class MzImage:
    """An MZ program's unrelocated load image. relocs: image offsets of the relocated words (ascending)."""

    def __init__(self, raw):
        if len(raw) < 0x1c or raw[:2] != b'MZ':
            raise FormatError('not an MZ program')
        w = struct.unpack_from('<14H', raw)
        last, pages, nrel, hdr_par = w[1], w[2], w[3], w[4]
        size = pages * 512 - ((512 - last) if last else 0)
        header = hdr_par * 16
        if not (0x1c <= header <= size <= len(raw)):
            raise FormatError(f'inconsistent MZ sizes (header {header:#x}, image end {size:#x}, file {len(raw):#x})')
        table = w[12]
        if table + 4 * nrel > header:
            raise FormatError('relocation table outside the header')
        self.raw, self.header, self.size = raw, header, size
        self.img = raw[header:size]
        self.ss, self.sp, self.ip, self.cs, self.minalloc = w[7], w[8], w[10], w[11], w[5]
        relocs = []
        for n in range(nrel):
            off, seg = struct.unpack_from('<HH', raw, table + 4 * n)
            a = seg * 16 + off
            if a + 2 > len(self.img):
                raise FormatError(f'relocation {n} ({seg:04X}:{off:04X}) outside the image')
            relocs.append(a)
        self.relocs = sorted(relocs)
        self.mask = bytearray(len(self.img))
        for a in self.relocs:
            self.mask[a] = self.mask[a + 1] = 1

    def relocated(self, load):
        """The image as DOS EXEC places it at segment LOAD: every relocated word += LOAD (mod 10000h)."""
        img = bytearray(self.img)
        for a in self.relocs:
            struct.pack_into('<H', img, a, (struct.unpack_from('<H', img, a)[0] + load) & 0xffff)
        return bytes(img)

    def entry_ds(self):
        """The data segment a Borland C0 startup loads first (`mov dx, imm16` at the entry), or None."""
        e = self.cs * 16 + self.ip
        return struct.unpack_from('<H', self.img, e + 1)[0] if self.img[e:e + 1] == b'\xba' else None

    def code_segments(self):
        """Segment values (unrelocated) of relocated far calls (9A off16 seg16): the code segments' bases."""
        segs = set()
        for a in self.relocs:
            if a >= 3 and self.img[a - 3] == 0x9a:
                segs.add(struct.unpack_from('<H', self.img, a)[0])
        return sorted(segs)

    def segment_of(self, offset):
        """The largest code-segment base at or below image OFFSET (a heuristic; verify per use)."""
        cands = [s for s in self.code_segments() if s * 16 <= offset]
        if not cands:
            raise FormatError(f'no code segment at or below {offset:#x}')
        return max(cands)


# ---------------------------------------------------------------- CC archives

def name_key(name):
    """The archives' 16-bit name hash (src/core/resources.c)."""
    a = 0
    for b in name.upper().encode('ascii'):
        a = ((a << 8) | (a >> 8)) & 0xffff
        a = (((a << 1) | (a >> 15)) + b) & 0xffff
    return a


def _decode_entry(raw, i):
    return bytes(((((x << 2) | (x >> 6)) + 0xac + (i * 8 + j) * 0x67) & 0xff) for j, x in enumerate(raw[2 + 8 * i:10 + 8 * i]))


def _encode_entry(plain, i):
    """Inverse of _decode_entry (tests build archives with it)."""
    out = bytearray()
    for j, d in enumerate(plain):
        x = (d - 0xac - (i * 8 + j) * 0x67) & 0xff
        out.append(((x >> 2) | (x << 6)) & 0xff)
    return bytes(out)


def directory(raw):
    """[(index, id, offset, size)] of a CC archive or state archive; bounds and unique ids checked."""
    if len(raw) < 2:
        raise FormatError('archive shorter than its count word')
    n = struct.unpack_from('<H', raw)[0]
    if 2 + 8 * n > len(raw):
        raise FormatError('directory runs past the archive')
    rows, ids = [], set()
    for i in range(n):
        e = _decode_entry(raw, i)
        ident, off, size = struct.unpack_from('<H', e)[0], int.from_bytes(e[2:5], 'little'), int.from_bytes(e[5:7], 'little')
        if not (2 + 8 * n <= off and off + size <= len(raw)):
            raise FormatError(f'member {i} ({ident:04X}) outside the archive')
        if ident in ids:
            raise FormatError(f'duplicate id {ident:04X}')
        ids.add(ident)
        rows.append((i, ident, off, size))
    return rows


def member(raw, name, xor=True):
    """A member's payload by name (asset bank XOR 35h; state bank raw). KeyError when absent."""
    k = name_key(name)
    for _i, ident, off, size in directory(raw):
        if ident == k:
            p = raw[off:off + size]
            return bytes(b ^ 0x35 for b in p) if xor else bytes(p)
    raise KeyError(name)


def cur_template(raw, world):
    """cur_create's initial-state archive (src/game/game_pairs.c, original 19314): the contiguous bytes after the
    directory, the sum of the first 5 (Clouds, world 0) or 6 (Darkside, world 1) entry sizes, XOR 35h."""
    rows = directory(raw)
    k = 5 + world
    if len(rows) < k:
        raise FormatError('archive has too few entries for a template')
    start = 2 + 8 * len(rows)
    total = sum(r[3] for r in rows[:k])
    if start + total > len(raw):
        raise FormatError('template runs past the archive')
    cur = bytes(b ^ 0x35 for b in raw[start:start + total])
    directory(cur)
    return cur


def evt_name(map_id):
    """maze%c%03u.evt (src/events/event_resources.c): '0' for maps <= 99, else 'x'."""
    return 'maze%c%03u.evt' % ('0' if map_id <= 99 else 'x', map_id)


def records(stream):
    """Length-prefixed event records; p[0] = length excluding itself. Raises on a truncated record."""
    at, out = 0, []
    while at < len(stream):
        n = stream[at]
        if n == 0:
            raise FormatError(f'zero-length record at {at}')
        if at + n + 1 > len(stream):
            raise FormatError(f'record at {at} runs past the stream')
        out.append(bytes(stream[at:at + n + 1]))
        at += n + 1
    return out


def load(path):
    return Path(path).read_bytes()
