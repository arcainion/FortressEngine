#!/usr/bin/env python3
"""Independent V1 wire/snapshot oracle for the FE-001 fixed test scenario.
Uses Python's explicit little-endian struct layouts, not the C++ encoder.
"""
from pathlib import Path
import re
import struct

def ref(kind, value, generation):
    return struct.pack("<BQQI", kind, 7, value, generation)

def envelope(request, tick, phase, sequence, tag, marker):
    header = struct.pack("<4sHBBQQQBQ", b"FEC1", 1, tag, 0, 7, request, tick, phase, sequence)
    return header + ref(3, 9, 1) + ref(tag, 1 if tag == 1 else 44, 2 if tag == 1 else 3) + struct.pack("<I", marker)

def main():
    records = [envelope(101, 0, 1, 1, 1, 0),
               envelope(102, 1, 2, 1, 2, 23),
               envelope(103, 1, 2, 2, 1, 0)]
    assert all(len(r) == 87 for r in records)
    snapshot = struct.pack("<4sHHQI", b"FEL1", 1, 0, 7, len(records)) + b"".join(records)
    digest = 14695981039346656037
    for byte in snapshot:
        digest = ((digest ^ byte) * 1099511628211) & ((1 << 64) - 1)
    source = (Path(__file__).resolve().parents[2] / "tests" / "canonical_command.cpp").read_text()
    golden = re.search(r'const std::string hex_expected=\s*"([0-9a-f]+)";', source)
    expected_digest = re.search(r'digest\(golden\)==UINT64_C\((0x[0-9a-f]+)\)', source)
    assert golden and golden[1] == snapshot.hex()
    assert expected_digest and int(expected_digest[1], 16) == digest
    print(f"FE-001 independent golden bytes={len(snapshot)} fnv1a64={digest:016x} PASS")

if __name__ == "__main__":
    main()
