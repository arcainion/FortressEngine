#!/usr/bin/env python3
"""Independent V1 migration and V2 canonical checkpoint byte oracle."""
from pathlib import Path
import struct
import zlib
import argparse

def ref(kind,value,gen):
    return struct.pack("<BQQI",kind,7,value,gen)

def envelope(req,tick,phase,seq,tag,marker):
    return (struct.pack("<4sHBBQQQBQ",b"FEC1",1,tag,0,7,req,tick,phase,seq)
            + ref(3,9,1)+ref(tag,1 if tag==1 else 44,2 if tag==1 else 3)
            + struct.pack("<I",marker))

def oracle(version):
    # World, settlement, retired actor (issued generations 1..2), live actor.
    identities=[(1,1,1,2,2),(2,1,44,3,3),(3,2,9,1,2),(3,1,10,1,1)]
    rows=b"".join(struct.pack("<BBQII",k,s,x,f,g) if version==1
                  else struct.pack("<BBHQII",k,s,1,x,f,g) for k,s,x,f,g in identities)
    slots=[(ref(2,44,3),1,ref(1,1,2)),(ref(3,10,1),2,ref(2,44,3))]
    refs=b"".join(a+struct.pack("<B",s)+(b"" if version==1 else struct.pack("<H",1))+b for a,s,b in slots)
    receipts=(struct.pack("<4sHHQI",b"FEL1",1,0,7,3)
              +envelope(101,0,1,1,1,0)+envelope(102,1,2,1,2,23)+envelope(103,1,2,2,1,0))
    assert len(receipts)==281
    blob=struct.pack("<4sHHQIII",f"FES{version}".encode(),version,0,7,len(identities),len(slots),len(receipts))+rows+refs+receipts
    return blob+struct.pack("<I",zlib.crc32(blob))

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument("--generate",action="store_true",help="explicit regeneration of synthetic fixtures")
    args=parser.parse_args()
    for version in (1,2):
        data=oracle(version)
        path=Path(__file__).resolve().parent/f"checkpoint_v{version}.hex"
        if args.generate: path.write_text(data.hex()+"\n")
        assert bytes.fromhex(path.read_text())==data
        print(f"FE-002 independent V{version} bytes={len(data)} crc32={zlib.crc32(data[:-4]):08x} PASS")
if __name__=="__main__": main()
