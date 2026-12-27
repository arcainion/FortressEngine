"""Independent on-disk FPH1, content-address and FPA1 ancestry checks."""
import hashlib
import importlib.util
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

spec = importlib.util.spec_from_file_location("archive_oracle", Path(__file__).parent.parent / "fe010/archive_oracle.py")
archive = importlib.util.module_from_spec(spec)
spec.loader.exec_module(archive)

def verify(root):
    head = (root / "trusted/head").read_bytes()
    assert len(head) == 76
    magic, revision, current, tail = struct.unpack("<4sQ32s32s", head)
    assert magic == b"FPH1" and revision >= 10
    def get(digest):
        data = (root / "data" / digest.hex()).read_bytes()
        assert hashlib.sha256(data).digest() == digest
        return data
    pending = get(tail)
    m, anchor, _, count, _, _ = archive.proof(pending)
    assert m == b"FPT1" and anchor == current and count >= 1
    visited = set()
    while current != bytes(32):
        assert current not in visited
        visited.add(current)
        cp = get(current)
        _, _, _, parent, proof, _ = archive.checkpoint(cp)
        archive.verify(None if parent == bytes(32) else get(parent), get(proof), cp, parent, current)
        current = parent
    assert len(visited) == 5
    print(f"FE-011 independent FPH1 ancestry PASS revision={revision} checkpoints={len(visited)} tail_commands={count}")

if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="fe011-oracle-") as work:
        root = Path(work) / "store"
        subprocess.run([str(Path(sys.argv[1]).resolve()), str(root), "--retain"], check=True)
        verify(root)
