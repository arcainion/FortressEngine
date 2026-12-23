#!/usr/bin/env python3
"""Independent integer/struct oracle for synthetic FES3 checkpoints and RNG."""
import argparse
from pathlib import Path
import struct
import zlib

HERE = Path(__file__).resolve().parent
MASK = 2**64 - 1
SEED = 0x123456789ABCDEF0

def mix(x):
    x = ((x ^ (x >> 30)) * 0xbf58476d1ce4e5b9) & MASK
    x = ((x ^ (x >> 27)) * 0x94d049bb133111eb) & MASK
    return x ^ (x >> 31)

def rng(seed, scope, ns, value, generation, index):
    h = mix(seed ^ 0x46452d524e472d31)
    for v in (scope, ns, value, generation):
        h = mix(h ^ v)
    return mix((h + 0x9e3779b97f4a7c15 * (index + 1)) & MASK)

def digest(data):
    h = 14695981039346656037
    for byte in data:
        h = ((h ^ byte) * 1099511628211) & MASK
    return h

def seal(b):
    return b + struct.pack("<I", zlib.crc32(b))

def endpoint(kind, value, generation):
    return struct.pack("<BQQI", kind, 7, value, generation)

def command(req, tick, phase, seq, tag, marker):
    return (struct.pack("<4sHBBQQQBQ", b"FEC1", 1, tag, 0, 7, req, tick, phase, seq)
            + endpoint(3, 10, 1) + endpoint(tag, 1 if tag == 1 else 44, 2 if tag == 1 else 3)
            + struct.pack("<I", marker))

def envelope(inner, clock, streams, legacy=3):
    tick, phase, seq = clock
    head = struct.pack("<4sHHQQBBQQIII", b"FES3", 3, 1, 7, SEED, 1, phase, tick, seq,
                       legacy, len(inner), len(streams))
    return seal(head + inner + b"".join(struct.pack("<BQIQ", *s) for s in streams))

def fixtures():
    inner = bytes.fromhex((HERE.parent / "fe002/checkpoint_v2.hex").read_text())
    # Independently extend the nested authority's exact ledger with two valid
    # live-actor commands, preserving all original identity/reference rows.
    assert inner[:4] == b"FES2" and len(inner) == 483
    nested = bytearray(inner[:-4])
    old_len = struct.unpack_from("<I", nested, 24)[0]
    ledger = len(nested) - old_len
    assert nested[ledger:ledger+4] == b"FEL1"
    struct.pack_into("<I", nested, 24, old_len + 174)
    struct.pack_into("<I", nested, ledger+16, 5)
    nested += command(104, 2, 1, 1, 1, 0) + command(105, 2, 2, 1, 2, 23)
    rows = [(1,1,2,1), (2,1,2,2), (3,44,3,1), (4,10,1,2)]
    return {"migrated.hex": envelope(inner, (1,2,2), []),
            "continued.hex": envelope(seal(nested), (3,1,1), rows)}

def independent_replay():
    rows = b"".join(struct.pack("<BBHQII", k, 1, 1, value, gen, gen)
                    for k,value,gen in ((1,1,2),(2,44,3),(3,10,1)))
    receipts = (struct.pack("<4sHHQI", b"FEL1", 1, 0, 7, 240)
                + b"".join(command(i, i, 5, 1, 1 if i % 2 else 2, 0 if i % 2 else 23)
                           for i in range(1,241)))
    inner = seal(struct.pack("<4sHHQIII", b"FES2", 2, 0, 7, 3, 0, len(receipts)) + rows + receipts)
    return envelope(inner, (240,5,1), [(1,1,2,120),(3,44,3,120),(4,10,1,240)], legacy=0)

def vector_text():
    lines = []
    # All namespaces, varied seeds/scopes/IDs/generations, and counter boundary.
    for seed in (0, SEED, MASK):
        for scope in (7, MASK):
            for ns, value, gen in ((1,1,2),(2,1,2),(3,44,3),(4,10,1),(1,MASK,2**32-1)):
                for counter in (0,1,2,31,MASK-1):
                    lines.append(" ".join(str(v) for v in
                        (seed,scope,ns,value,gen,counter,rng(seed,scope,ns,value,gen,counter))))
    return "\n".join(lines)+"\n"

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--generate", action="store_true")
    args = parser.parse_args()
    for filename, data in fixtures().items():
        path = HERE / filename
        if args.generate: path.write_text(data.hex()+"\n")
        assert bytes.fromhex(path.read_text()) == data
        print(f"FE-003 {filename} bytes={len(data)} crc32={zlib.crc32(data[:-4]):08x} fnv1a64={digest(data):016x} PASS")
    path = HERE / "rng_vectors.txt"
    expected = vector_text()
    if args.generate: path.write_text(expected)
    assert path.read_text() == expected
    print(f"FE-003 independent RNG vectors={len(expected.splitlines())} PASS")
    replay = independent_replay()
    assert digest(replay) == 0x9ed16bad5aa3a04a
    print(f"FE-003 240-command independent replay bytes={len(replay)} fnv1a64={digest(replay):016x} PASS")

if __name__ == "__main__":
    main()
