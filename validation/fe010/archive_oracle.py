#!/usr/bin/env python3
"""Independent FPA1/FPT1 framing, checkpoint hash and exact ancestry checks.
The expected head must come from an independent trusted source in deployment.
Native replay is performed separately by the C++ contract test.
"""
import argparse
import hashlib
import struct
import zlib
from pathlib import Path

def require(ok, reason):
    if not ok:
        raise ValueError(reason)

def digest(data):
    return hashlib.sha256(data).digest()

def crc(data):
    require(len(data) >= 4 and zlib.crc32(data[:-4]) == struct.unpack_from("<I", data, len(data)-4)[0], "CRC")

def checkpoint(data):
    crc(data)
    require(len(data) >= 108, "short FPA1")
    magic, version, generation, commands, events, parent, proof, size, rows = struct.unpack_from("<4sIQQQ32s32sII", data)
    require(magic == b"FPA1" and version == 1 and generation and rows <= 65536 and len(data) == 108+size+81*rows, "FPA1 framing")
    state = data[104:104+size]
    require(state[:4] == b"FEI1", "native ledger")
    previous = (0,0)
    for i in range(rows):
        world, uid, epoch, observed = struct.unpack_from("<QIQB", data,104+size+i*81)
        require((world,uid)>previous and world and uid and epoch and observed in (0,1), "epoch row")
        previous=(world,uid)
    return generation,commands,events,parent,proof,state

def proof(data):
    crc(data)
    magic, version, base, final, count = struct.unpack_from("<4s4I", data)
    require(magic in (b"FEP3",b"FPT1") and version==1 and count<=8192 and base+final<=len(data)-24, "proof framing")
    p=20+base
    limit=len(data)-4-final
    rotations=events=0
    for _ in range(count):
        require(p+56<=limit,"short command")
        op=struct.unpack_from("<I",data,p)[0]
        units=struct.unpack_from("<I",data,p+48)[0]
        if op == 9:
            world, action, b, c = struct.unpack_from("<4Q", data, p+4)
            require(world and 1<=action<=6 and not b and not c and not units, "environmental command")
        p+=52+32*units
        require(1<=op<=9 and units<=64 and p+4<=limit,"command")
        n=struct.unpack_from("<I",data,p)[0]
        p+=4
        require(n>=8 and p+n<=limit,"receipt")
        trace, production=struct.unpack_from("<II",data,p)
        require(n==8+60*trace+73*production,"receipt row sizes")
        if op == 9:
            require(not trace and not production, "environmental command receipt")
        events+=trace+production
        rotations+=op==8
        p+=n
    require(p==limit,"trailing command bytes")
    return magic,data[20:20+base],data[limit:-4],count,events,rotations

def verify(previous, segment, current, trusted_previous, expected_head):
    require(digest(current)==expected_head,"head")
    generation, commands, events, parent, proof_hash, state=checkpoint(current)
    magic, baseline, end, count, event_count, rotations=proof(segment)
    require(proof_hash==digest(segment) and state==end,"proof digest/endpoint")
    if previous is None:
        require(magic==b"FEP3" and parent==bytes(32) and baseline[:4]==b"FEP2","genesis")
        old_gen=old_commands=old_events=0
    else:
        require(digest(previous)==trusted_previous==parent==baseline and magic==b"FPT1","ancestry")
        old_gen,old_commands,old_events,*_=checkpoint(previous)
    require((generation,commands,events)==(old_gen+rotations+1,old_commands+count,old_events+event_count),"counters")

def main(prefix):
    a=Path(prefix+"-genesis.fpa").read_bytes()
    x=Path(prefix+"-genesis.fep").read_bytes()
    b=Path(prefix+"-next.fpa").read_bytes()
    y=Path(prefix+"-next.fpt").read_bytes()
    first, head=digest(a),digest(b)
    verify(None,x,a,None,first)
    verify(a,y,b,first,head)
    rejected=0
    for prev,segment,current,trust,expected in [
        (a,y,b,bytes(32),head),(a,x,b,first,head),(a,y,b[:-1],first,head),
        (a,y[:-1],b,first,head),(a,y,b,first,bytes(32))]:
        try:verify(prev,segment,current,trust,expected)
        except ValueError:rejected+=1
        else:raise AssertionError("accepted invalid chain")
    print(f"FE-010 independent FPA1 ancestry PASS segments=2 rejected={rejected} head={head.hex()}")

if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("prefix")
    main(p.parse_args().prefix)
