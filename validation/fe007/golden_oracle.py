#!/usr/bin/env python3
"""Independent FEP2 framing and fresh-recipe provenance rows."""
import argparse
import struct
import zlib
from pathlib import Path
HERE = Path(__file__).resolve().parent

def fixtures():
    tail = bytes.fromhex((HERE.parent / 'fe006/empty_production.hex').read_text())
    header = struct.pack('<4sHHQQQQIIII', b'FEP2', 2, 0, 7, 0, 0, 0, 0, 0, 0, len(tail))
    raw = header + tail
    empty = raw + struct.pack('<I', zlib.crc32(raw))
    rows = b''.join(struct.pack('<QI8iQQQiB', *e) for e in [
        (1, 0, 1, 0, 0, 1, 0, 1, 0, 3, 1, 0, 6, 6, 1),
        (1, 0, 3, 0, 0, 2, 3, 2, 5, 6, 2, 3, 7, 7, 1),
        (1, 0, 4, 0, 0, 4, 5, 6, 6, 7, 4, 5, 8, 8, 1),
    ])
    assert len(header) == 56 and len(empty) == 500 and len(rows) == 219
    return {'empty_session.hex': empty, 'fresh_provenance.hex': rows}

if __name__ == '__main__':
    p = argparse.ArgumentParser()
    p.add_argument('--generate', action='store_true')
    args = p.parse_args()
    for name, data in fixtures().items():
        path = HERE / name
        if args.generate:
            path.write_text(data.hex() + '\n')
        assert bytes.fromhex(path.read_text()) == data
        print(f'FE-007 {name} bytes={len(data)} crc32={zlib.crc32(data):08x} PASS')
