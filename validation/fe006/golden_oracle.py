#!/usr/bin/env python3
"""Independent FEP1 canonical empty framing and command encoding."""
import argparse
import struct
import zlib
from pathlib import Path
HERE = Path(__file__).resolve().parent
def fixtures():
    base = bytes.fromhex((HERE.parent / 'fe005/empty_exchange.hex').read_text())
    raw = struct.pack('<4sHHQIIII', b'FEP1', 1, 0, 7, len(base), 0, len(base), 0) + base + base
    empty = raw + struct.pack('<I', zlib.crc32(raw))
    rows = b''.join(struct.pack('<BQQQQIII', *x) for x in [
        (1, 1, 1, 0, 0, 0, 0, 0), (2, 1, 1, 0, 0, 0, 0, 0),
        (3, 1, 1, 1, 2, 4, 4, 1), (4, 0, 1, 0, 0, 0, 0, 0)])
    assert len(empty) == 440 and len(rows) == 180
    return {'empty_production.hex': empty, 'command_rows.hex': rows}
if __name__ == '__main__':
    p = argparse.ArgumentParser()
    p.add_argument('--generate', action='store_true')
    for name, data in fixtures().items():
        path = HERE / name
        if p.parse_args().generate:
            path.write_text(data.hex() + '\n')
        assert bytes.fromhex(path.read_text()) == data
        print(f'FE-006 {name} bytes={len(data)} crc32={zlib.crc32(data):08x} PASS')
