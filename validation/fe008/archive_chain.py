#!/usr/bin/env python3
"""External SHA-256 anchoring of ordered FET1 segments.

Native replay is required separately: a digest proves integrity/ancestry only
relative to an independently retained trusted head, not simulation correctness.
"""
import argparse
import hashlib
import json
import struct
import zlib
from pathlib import Path

DOMAIN = b"FortressEngine/FET1/archive/v1\x00"
ZERO = bytes(32)
MAX_IMAGE = 8 * 1024 * 1024

def unpack(data):
    if len(data) < 28:
        raise ValueError("short segment")
    magic, version, base, end, count, events = struct.unpack_from("<4s5I", data)
    if (magic != b"FET1" or version != 1 or not 28 <= base <= MAX_IMAGE
            or not 28 <= end <= MAX_IMAGE or count > 4096 or events > 65536
            or len(data) != 28 + base + end + count * 24 + events * 60
            or zlib.crc32(data[:-4]) != struct.unpack_from("<I", data, len(data)-4)[0]):
        raise ValueError("invalid FET1 framing")
    start, final = data[24:24+base], data[-4-end:-4]
    cursor, limit, total = 24+base, len(data)-4-end, 0
    for _ in range(count):
        if cursor+24 > limit:
            raise ValueError("truncated command")
        op, recipe, x, y, z, n = struct.unpack_from("<5iI", data, cursor)
        cursor += 24
        if op not in (1, 2) or (op == 1 and any((recipe,x,y,z))) or n > 8192 or cursor+60*n > limit:
            raise ValueError("invalid command")
        for i in range(n):
            if struct.unpack_from("<I", data, cursor+60*i+4)[0] != i:
                raise ValueError("invalid event ordinal")
        cursor += n*60
        total += n
    if cursor != limit or total != events:
        raise ValueError("event count mismatch")
    return start, final

def chain(segments):
    previous, prior_end, rows = ZERO, None, []
    for index, data in enumerate(segments, 1):
        start, end = unpack(data)
        if prior_end is not None and prior_end != start:
            raise ValueError("noncontiguous native checkpoints")
        digest = hashlib.sha256(DOMAIN + previous + struct.pack("<QQ", index, len(data)) + data).digest()
        rows.append({"index": index, "segment_sha256": hashlib.sha256(data).hexdigest(),
                     "previous": previous.hex(), "head": digest.hex()})
        previous, prior_end = digest, end
    if not rows:
        raise ValueError("empty archive")
    return {"version": 1, "segments": rows, "head": previous.hex()}

def verify(segments, manifest, trusted_head):
    actual = chain(segments)
    if actual != manifest or actual["head"] != trusted_head:
        raise ValueError("archive does not match trusted head")
    return actual

def self_test(paths):
    segments = [p.read_bytes() for p in paths]
    manifest = chain(segments)
    head = manifest["head"]
    verify(segments, manifest, head)
    rejected = 0
    for bad in (segments[::-1], segments[:-1], [segments[0], segments[0]]):
        try:
            verify(bad, manifest, head)
        except ValueError:
            rejected += 1
        else:
            raise AssertionError("invalid chain accepted")
    tampered = bytearray(segments[0])
    tampered[-1] ^= 1
    try:
        verify([bytes(tampered), *segments[1:]], manifest, head)
    except ValueError:
        rejected += 1
    else:
        raise AssertionError("corruption accepted")
    # An attacker can reseal a row and recompute the manifest, but cannot match
    # a previously retained head. Native replay independently rejects the row.
    first = bytearray(segments[0])
    base = struct.unpack_from("<I",first,8)[0]
    p = 24+base
    while True:
        n = struct.unpack_from("<I",first,p+20)[0]
        p += 24
        if n:
            first[p+8] ^= 1
            break
    struct.pack_into("<I",first,len(first)-4,zlib.crc32(first[:-4]))
    forged = [bytes(first),*segments[1:]]
    try:
        verify(forged,chain(forged),head)
    except ValueError:
        rejected += 1
    else:
        raise AssertionError("forged head accepted")
    print(f"FET1 external archive chain PASS segments={len(segments)} rejected={rejected} head={head}")

if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("mode", choices=("create","verify","self-test"))
    p.add_argument("segments", nargs="+", type=Path)
    p.add_argument("--manifest", type=Path)
    p.add_argument("--trusted-head")
    a = p.parse_args()
    if a.mode == "self-test":
        self_test(a.segments)
    elif a.mode == "create":
        if not a.manifest:
            p.error("--manifest required")
        result = chain([path.read_bytes() for path in a.segments])
        a.manifest.write_text(json.dumps(result, indent=2)+"\n")
        print(result["head"])
    else:
        if not a.manifest or not a.trusted_head:
            p.error("--manifest and --trusted-head required")
        result = verify([path.read_bytes() for path in a.segments],
                        json.loads(a.manifest.read_text()),a.trusted_head)
        print("PASS",result["head"])
