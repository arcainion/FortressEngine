#!/usr/bin/env python3
"""Independent little-endian custody and empty adapter checkpoint oracle."""
import argparse
from pathlib import Path
import struct
import zlib

HERE = Path(__file__).resolve().parent

def seal(b):
    return b + struct.pack("<I", zlib.crc32(b))

def custody(lots, receipts, scope=7):
    # independent state derivation: no redundant mutable balance fields
    owner = {i: w for i, m, q, w in lots}
    escrow = {}
    for r, i, a, b, stage in receipts:
        assert owner[i] == a and i not in escrow and a != b
        owner[i] = b if stage == 2 else a if stage == 3 else 0
        if stage == 1:
            escrow[i] = r
    blob = seal(struct.pack("<4sHHQII", b"FCL1", 1, 0, scope, len(lots), len(receipts))
                + b"".join(struct.pack("<QBQQ", *row) for row in lots)
                + b"".join(struct.pack("<QQQQB", *row) for row in receipts))
    return blob, owner, escrow

def fixtures():
    lots = [(11,1,20,1), (12,5,7,2), (13,6,9,1)]
    receipts = [(1,11,1,2,2), (2,12,2,1,3), (3,13,1,2,1)]
    blob, owner, escrow = custody(lots, receipts)
    assert owner == {11:2,12:2,13:0} and escrow == {13:3}
    empty_custody, _, _ = custody([], [])
    fel = struct.pack("<4sHHQI", b"FEL1", 1, 0, 7, 0)
    fes2 = seal(struct.pack("<4sHHQIII", b"FES2", 2, 0, 7, 0, 0, len(fel)) + fel)
    fes3 = seal(struct.pack("<4sHHQQBBQQIII", b"FES3", 3, 1, 7, 42, 0, 0, 0, 0, 0, len(fes2), 0) + fes2)
    adapter = seal(struct.pack("<4sHHQIII", b"FEA1", 1, 0, 7, len(fes3), len(empty_custody), 0) + fes3 + empty_custody)
    return {"custody.hex":blob, "empty_adapter.hex":adapter}

def main():
    p = argparse.ArgumentParser()
    p.add_argument("--generate", action="store_true")
    args = p.parse_args()
    for name, data in fixtures().items():
        path = HERE / name
        if args.generate:
            path.write_text(data.hex()+"\n")
        assert bytes.fromhex(path.read_text()) == data
        print(f"FE-004 {name} bytes={len(data)} crc32={zlib.crc32(data[:-4]):08x} PASS")
if __name__ == "__main__":
    main()
