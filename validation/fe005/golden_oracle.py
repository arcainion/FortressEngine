#!/usr/bin/env python3
"""Independent FEI1 framing and arrived/cancelled/in-transit lineage oracle."""
import argparse
from pathlib import Path
import struct
import zlib
HERE=Path(__file__).resolve().parent
def seal(data):return data+struct.pack("<I",zlib.crc32(data))
def fixtures():
    inner=bytes.fromhex((HERE.parent/"fe004/empty_adapter.hex").read_text())
    empty=seal(struct.pack("<4sHHQIII",b"FEI1",1,0,7,len(inner),0,0)+inner)
    rows=b"".join(struct.pack("<QBQIB",*x) for x in [(1,1,1,1,0),(2,5,2,1,0)])
    events=[(1,1,1,2,1,2,3,3,1,4,4,1,2),
            (2,1,2,1,2,3,4,4,1,4,4,0,3),
            (3,1,2,1,3,0,4,4,1,5,5,1,1)]
    owner,uid=1,1
    for r,i,a,b,src,dst,*rest in events:
        assert (owner,uid)==(a,src)
        stage=rest[-1]
        owner,uid=(b,dst) if stage==2 else (a,dst) if stage==3 else (0,0)
    assert (owner,uid)==(0,0)
    rows+=b"".join(struct.pack("<QQQQII6IB",*x) for x in events)
    assert len(rows)==239
    return {"empty_exchange.hex":empty,"lineage_rows.hex":rows}
def main():
    p=argparse.ArgumentParser();p.add_argument("--generate",action="store_true");a=p.parse_args()
    for name,data in fixtures().items():
        path=HERE/name
        if a.generate:path.write_text(data.hex()+"\n")
        assert bytes.fromhex(path.read_text())==data
        print(f"FE-005 {name} bytes={len(data)} crc32={zlib.crc32(data):08x} PASS")
if __name__=="__main__":main()
