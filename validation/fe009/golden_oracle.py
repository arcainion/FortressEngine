#!/usr/bin/env python3
"""Independent empty FEP3 encoding, retaining the prior FEP2/FEI1 bytes."""
import struct
import zlib
from pathlib import Path
import argparse
here = Path(__file__).resolve().parent
anchor = bytes.fromhex((here.parent/'fe007/empty_session.hex').read_text())
final = bytes.fromhex((here.parent/'fe005/empty_exchange.hex').read_text())
raw = struct.pack('<4s4I', b'FEP3', 1, len(anchor), len(final), 0) + anchor + final
data = raw + struct.pack('<I', zlib.crc32(raw))
p = argparse.ArgumentParser()
p.add_argument('--generate', action='store_true')
a = p.parse_args()
path = here/'empty_unified.hex'
if a.generate:
    path.write_text(data.hex()+'\n')
assert bytes.fromhex(path.read_text()) == data
print(f'FE-009 independent FEP3 bytes={len(data)} crc32={zlib.crc32(data):08x} PASS')
