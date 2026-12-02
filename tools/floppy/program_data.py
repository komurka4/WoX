"""Extract/check original floppy edition rows, or generate C from src/data_floppy only.

Research: --extract/--check-original require explicit --cd and --floppy originals.
Build: --c uses only the checked-in JSON; never opens, probes or requires XEEN.DAT.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[2]
CD_HASH = '88704c229ada806289dc4a513f77c88e1966fb8e3cf1d23652c748a7a7cd1687'
FLOPPY_HASH = 'de1871e451c6ac53a2b3d8ebb45ac269c6d3af8f46f606957f2bc1a0c2a8cbe3'


def encode(value):
    return json.dumps(value, indent=1) + '\n'


def original_rows(cd_path, floppy_path):
    sys.path.insert(0, str(ROOT / 'tools/floppy'))
    from formats import MzImage
    import edition_map as EM
    roles = json.loads((ROOT / 'tools/floppy/data_roles.json').read_text())
    cd_raw, floppy_raw = cd_path.read_bytes(), floppy_path.read_bytes()
    if hashlib.sha256(cd_raw).hexdigest() != CD_HASH or hashlib.sha256(floppy_raw).hexdigest() != FLOPPY_HASH:
        raise ValueError('original program digest mismatch')
    cd, floppy = MzImage(cd_raw), MzImage(floppy_raw)
    rows = []
    for role in roles['rows']:
        row = dict(role)
        fo, fn = int(row['floppy_offset'], 16), row['floppy_size']
        row['floppy_hex'] = floppy.img[0x47260 + fo:0x47260 + fo + fn].hex()
        for pair in row.get('readers', []):
            def window(mz, pc):
                return [(m, b[:1] if m == 'lcall' else b)
                        for m, b in EM.skeleton(mz.img, int(pc, 16) - 0x10000, pair['instructions'])]
            if window(cd, pair['cd']) != window(floppy, pair['floppy']):
                raise ValueError('reader skeleton mismatch: ' + row['id'])
            for edition, mz in (('cd', cd), ('floppy', floppy)):
                at = int(pair[edition], 16) - 0x10000
                ins = list(EM._MD.disasm(mz.img[at:at + 8 * pair['instructions']], at))[:pair['instructions']]
                raw = b''.join(i.bytes for i in ins)
                pair[edition + '_bytes'] = raw.hex()
                if struct.pack('<H', int(row[edition + '_offset'], 16)) not in raw:
                    raise ValueError('reader does not encode the row offset: ' + row['id'])
        if row['mode'] not in ('protection', 'text'):
            co, cn = int(row['cd_offset'], 16), row['cd_size']
            row['cd_hex'] = cd.img[0x481D0 + co:0x481D0 + co + cn].hex()
        else:
            at = int(row['floppy_reader'], 16) - 0x10000
            row['reader_bytes'] = next(EM._MD.disasm(floppy.img[at:at + 16], at)).bytes.hex()
            if row['id'] == 'PROMPT':
                if struct.unpack_from('<H', floppy.img, 0x47260 + 0x5396)[0] != fo:
                    raise ValueError('protection prompt pointer disagrees')
            elif struct.pack('<H', fo) not in bytes.fromhex(row['reader_bytes']):
                raise ValueError(row['mode'] + ' reader does not encode its offset')
        rows.append(row)
    digest = 0xcbf29ce484222325
    for byte in cd.img[0x481D0:0x481D0 + 0x8C4C]:
        digest = ((digest ^ byte) * 0x100000001b3) & 0xffffffffffffffff
    return {'format': 1, 'native_layout': 'CD', 'cd_ds_fnv1a64': f'{digest:016x}', 'source_sha256': {'cd': CD_HASH, 'floppy': FLOPPY_HASH}, 'rows': rows}


def load(data):
    raw = (data / 'edition.json').read_bytes()
    manifest = json.loads((data / 'manifest.json').read_text())
    if hashlib.sha256(raw).hexdigest() != manifest['edition_sha256']:
        raise ValueError('edition.json digest mismatch')
    source = json.loads(raw)
    if source['format'] != 1 or source['native_layout'] != 'CD' or source['source_sha256'] != {'cd': CD_HASH, 'floppy': FLOPPY_HASH}:
        raise ValueError('unexpected edition source identity/layout')
    occupied, ids = set(), set()
    for row in source['rows']:
        if row['id'] in ids:
            raise ValueError('duplicate edition row')
        ids.add(row['id'])
        f = bytes.fromhex(row['floppy_hex'])
        if len(f) != row['floppy_size'] or int(row['floppy_offset'], 16) + len(f) > 0x8F88:
            raise ValueError('floppy extent mismatch')
        if row['mode'] not in ('overlay', 'external', 'protection', 'text'):
            raise ValueError('unknown edition row mode')
        if row['mode'] in ('protection', 'text'):  # floppy-only strings (no CD slot): by role
            if not f or f[-1] != 0 or 0 in f[:-1]:
                raise ValueError('invalid ' + row['mode'] + ' string')
            continue
        c = bytes.fromhex(row['cd_hex'])
        off = int(row['cd_offset'], 16)
        if len(c) != row['cd_size'] or off + len(c) > 0x8C4C:
            raise ValueError('CD extent mismatch')
        span = set(range(off, off + len(c)))
        if occupied & span:
            raise ValueError('overlapping edition CD spans')
        occupied |= span
        if row['mode'] == 'overlay' and len(f) > len(c):
            raise ValueError('floppy overlay exceeds its CD slot')
        if row['mode'] == 'external' and (not f or f[-1] != 0 or 0 in f[:-1]):
            raise ValueError('invalid external string')
    return source


def read_ranges():
    """Original floppy DS ranges observed by the existing connected routes (no state changes): the compiled
    edition rows, then the census-only context tables (Phase 365/366; a table's whole CD-partition extent, its
    unestablished slots included), the texts their slots pair (Phase 366) and the immediate-referenced texts (Phase 367):
    classification evidence, no overlay."""
    rows = [(r['id'], int(r['floppy_offset'], 16), r['floppy_size'])
            for r in load(ROOT / 'src/data_floppy')['rows']]
    roles = json.loads((ROOT / 'tools/floppy/data_roles.json').read_text())
    return (rows + [(r['id'], int(r['floppy_offset'], 16), r['size']) for r in roles.get('context_rows', [])]
            + [(t['id'], int(t['floppy_offset'], 16), t['floppy_size']) for t in roles.get('slot_texts', [])]
            + [(t['id'], int(t['floppy_offset'], 16), t['floppy_size']) for t in roles.get('immediate_texts', [])])


def read_attribution():
    """Phase 368 (observation only): the floppy formatter whose reads the route observer attributes, and its four
    near call sites (linear decode of the original floppy image). 116BC (push bp; mov bp, sp; sub sp, 96h) holds the
    format scan (1172F) and the %s strlen (116DC) that read the observed texts; 14BBF and 14BE0 lie in the BP-frame far
    wrappers 14BA2 (the counterpart of the CD's sprintf 0:4BBA) and 14BC4, so the far caller is read from their frame."""
    return {'formatter': 0x116BC, 'sites': {0x11E08: None, 0x141EF: None, 0x14BBF: '14BA2', 0x14BE0: '14BC4'}}


def generate(source):
    out = ['/* Generated from src/data_floppy by tools/floppy/program_data.py; do not edit. */',
           'typedef enum { FLOPPY_OVERLAY, FLOPPY_EXTERNAL, FLOPPY_PROTECTION, FLOPPY_TEXT } floppy_data_kind;',
           'typedef struct { const char *id; floppy_data_kind kind; uint16_t cd_offset, floppy_offset;',
           '    size_t cd_size, floppy_size; const uint8_t *cd, *floppy; } floppy_data_row;']
    out.append('#define FLOPPY_CD_BASE_FNV UINT64_C(0x' + source['cd_ds_fnv1a64'] + ')')
    rows = source['rows']
    for j, r in enumerate(rows):
        for edition in ('cd', 'floppy'):
            if edition + '_hex' in r:
                value = ''.join('\\x%02x' % b for b in bytes.fromhex(r[edition + '_hex']))
                out.append(f'static const uint8_t floppy_{edition}_{j}[] = "{value}";')
    out.append('static const floppy_data_row FLOPPY_DATA[] = {')
    for j, r in enumerate(rows):
        cd = f'floppy_cd_{j}' if 'cd_hex' in r else 'NULL'
        out.append('    {"%s", FLOPPY_%s, 0x%su, 0x%su, %su, %su, %s, floppy_floppy_%s},' %
                   (r['id'], r['mode'].upper(), r.get('cd_offset', '0000'), r['floppy_offset'],
                    r.get('cd_size', 0), r['floppy_size'], cd, j))
    out.append('};')
    protection = [j for j, r in enumerate(rows) if r['mode'] == 'protection']
    expected = ['PROMPT', 'INCORRECT_LINE', 'INCORRECT', 'TABLE_DARKSIDE', 'TABLE_CLOUDS']
    if [rows[j]['id'] for j in protection] != expected:
        raise ValueError('protection enum order mismatch')
    out.append('static const char *const PROTECTION_TEXTS[] = {' +
               ', '.join(f'(const char *)floppy_floppy_{j}' for j in protection) + '};')
    # Phase 377: the floppy-only texts of the floppy title menu (xeen_floppy_text order in edition.h)
    texts = [j for j, r in enumerate(rows) if r['mode'] == 'text']
    if [rows[j]['id'] for j in texts] != ['CREDITS_BACKGROUND', 'CREDITS']:
        raise ValueError('floppy text enum order mismatch')
    out.append('static const char *const FLOPPY_TEXTS[] = {' +
               ', '.join(f'(const char *)floppy_floppy_{j}' for j in texts) + '};')
    return '\n'.join(out) + '\n'


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--data', type=Path, default=ROOT / 'src/data_floppy')
    mode = ap.add_mutually_exclusive_group(required=True)
    mode.add_argument('--extract', action='store_true')
    mode.add_argument('--check-original', action='store_true')
    mode.add_argument('--c', type=Path)
    ap.add_argument('--cd', type=Path)
    ap.add_argument('--floppy', type=Path)
    args = ap.parse_args()
    try:
        if args.extract or args.check_original:
            if not args.cd or not args.floppy:
                raise ValueError('research requires explicit --cd and --floppy original paths')
            source = original_rows(args.cd, args.floppy)
            raw = encode(source)
            manifest = encode({'edition_sha256': hashlib.sha256(raw.encode()).hexdigest()})
            if args.extract:
                args.data.mkdir(parents=True, exist_ok=True)
                (args.data / 'edition.json').write_text(raw)
                (args.data / 'manifest.json').write_text(manifest)
            elif (args.data / 'edition.json').read_text() != raw or (args.data / 'manifest.json').read_text() != manifest:
                raise ValueError('floppy sources differ from original extraction')
        source = load(args.data)
        if args.c:
            args.c.parent.mkdir(parents=True, exist_ok=True)
            args.c.write_text(generate(source))
        print(f"PASS: {len(source['rows'])} floppy data rows")
        return 0
    except (OSError, ValueError, KeyError) as error:
        print('INCOMPLETE: ' + str(error), file=sys.stderr)
        return 2


if __name__ == '__main__':
    sys.exit(main())
