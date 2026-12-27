"""Actual process exits with an independently decoded durable client receipt."""
import hashlib
import pathlib
import struct
import subprocess
import sys
import tempfile

def call(exe, *args, expected=0):
    r = subprocess.run([str(exe), *map(str, args)], check=False)
    assert r.returncode == expected, (args, r.returncode, expected)

def decode(path):
    b = path.read_bytes()
    assert b[:4] == b"FPR1" and b[4] in (0, 1)
    assert len(b) == 113 + 76*b[4] and hashlib.sha256(b[:-32]).digest() == b[-32:]
    def head(p):
        assert b[p:p+4] == b"FPH1"
        return struct.unpack_from("<Q", b, p+4)[0], b[p:p+76]
    previous = head(5) if b[4] else None
    candidate = head(5+76*b[4])
    assert candidate[0] == (previous[0]+1 if previous else 1)
    return previous, candidate

def main(exe):
    call(exe)
    with tempfile.TemporaryDirectory() as tmp:
        for op in ("append", "seal"):
            for stage in (3, 4):  # before_head and after_head
                p = pathlib.Path(tmp)/f"{op}-{stage}"
                call(exe, "init", p)
                assert decode(p/"genesis"/"attempt")[0] is None
                if op == "seal":
                    call(exe,"append",p,-1)
                call(exe,op,p,stage,expected=71)
                name = "seal" if op=="seal" else "attempt"
                old,new = decode(p/name/"attempt")
                assert (p/"authority"/"head").read_bytes() == (old if stage==3 else new)[1]
                call(exe,"inspect",p,name,1 if stage==3 else 0)
                if stage==3 and op=="append":
                    call(exe,"conflict",p)
                    call(exe,"append",p,-1) # identical attempt retry
                    call(exe,"inspect",p,name,0)
                    b=bytearray((p/name/"attempt").read_bytes());b[20]^=1
                    (p/name/"attempt").write_bytes(b)
                    call(exe,"corrupt",p)
    print("FE-014 persistent client receipt PASS append/seal exits=4 immutable conflict/retry and digest corruption PASS")

if __name__ == "__main__":
    main(pathlib.Path(sys.argv[1]).resolve())
