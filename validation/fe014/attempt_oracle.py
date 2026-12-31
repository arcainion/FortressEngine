"""Actual process exits with an independently decoded durable client receipt."""
import hashlib
import pathlib
import shutil
import struct
import subprocess
import sys
import tempfile
import time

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

def chronological(exe, prefix, ops=("chronological", "continuous", "certificate", "consolidation")):
    with tempfile.TemporaryDirectory() as tmp:
        for op in ops:
            for stage in (3, 4):
                p = pathlib.Path(tmp)/f"{op}-{stage}"
                if op.startswith(("bridge-","geological-")) and stage==4:
                    shutil.copytree(pathlib.Path(tmp)/f"{op}-seed",p)
                else:
                    call(exe, "init-chronological", p, prefix, *([op] if op.startswith(("hub-","connected-","bridge-","geological-")) or op in ("affected-hub","connected-intervention") else []))
                    if op.startswith(("bridge-","geological-")):shutil.copytree(p,pathlib.Path(tmp)/f"{op}-seed")
                call(exe, op, p, stage, expected=71)
                old,new=decode(p/"attempt"/"attempt")
                assert (p/"authority"/"head").read_bytes()==(old if stage==3 else new)[1]
                call(exe,"inspect",p,"attempt",1 if stage==3 else 0)
                if op=="connected-intervention":call(exe,"inspect-intervention",p,"pending" if stage==3 else "committed")
                if op in ("bridge-fluid-tick","bridge-hub-guard","bridge-dry","geological-batch","geological-integrated","geological-integrated-new","geological-custody","geological-multi"):call(exe,"inspect-fe050",p,op,"pending" if stage==3 else "committed")
                if stage==3:
                    receipt=(p/"attempt"/"attempt").read_bytes()
                    call(exe,op,p,-1)
                    assert (p/"attempt"/"attempt").read_bytes()==receipt
                    call(exe,"inspect",p,"attempt",0)
                    if op=="connected-intervention":call(exe,"inspect-intervention",p,"committed")
                    if op in ("bridge-fluid-tick","bridge-hub-guard","bridge-dry","geological-batch","geological-integrated","geological-integrated-new","geological-custody","geological-multi"):call(exe,"inspect-fe050",p,op,"committed")
                # A retry from the now-current head must not reuse the
                # original immutable client attempt or advance another tick.
                current=(p/"authority"/"head").read_bytes()
                call(exe,op,p,-1,expected=3)
                assert (p/"authority"/"head").read_bytes()==current==new[1]
    print(f"Durable operations {ops}: actual process exits={2*len(ops)} pre/post CAS, exact attempt retry and immutable conflict PASS")

def concurrent(exe, prefix, connected=False, causal=False, intervention=False, bridge=False):
    with tempfile.TemporaryDirectory() as tmp:
        for interrupted in (-1, 3):
            p=pathlib.Path(tmp)/str(interrupted)
            if bridge and interrupted==3:shutil.copytree(pathlib.Path(tmp)/"seed",p)
            else:
                call(exe,"init-chronological",p,prefix,*(["bridge-admission"] if bridge else ["connected-race"] if connected else []))
                if bridge:shutil.copytree(p,pathlib.Path(tmp)/"seed")
            before=(p/"authority"/"head").read_bytes()
            workers=[subprocess.Popen([str(exe),"race",str(p),mode,name,str(stage)])
                     for mode,name,stage in ((("bridge-admission" if bridge else "connected-intervention" if intervention else "causal-environment" if causal else "connected-arrival" if connected else "chronological"),"first",interrupted),(("bridge-cancel" if bridge else "connected-return" if connected else "continuous"),"second",-1))]
            try:
                deadline=time.monotonic()+(90 if connected else 25)
                while not all((p/name/"ready").exists() for name in ("first","second")):
                    assert time.monotonic()<deadline and all(w.poll() is None for w in workers),"producer barrier"
                    time.sleep(.01)
                a,b=(decode(p/name/"attempt") for name in ("first","second"))
                assert a[0]==b[0] and a[0][1]==before and a[1]!=b[1]
                (p/"release").touch()
                status=[w.wait(timeout=30) for w in workers]
                assert (status==[71,0] if interrupted==3 else sorted(status)==[0,3]),status
                winner=status.index(0)
                assert (p/"authority"/"head").read_bytes()==(a,b)[winner][1][1]
                for i,name in enumerate(("first","second")):
                    call(exe,"inspect",p,name,0 if i==winner else 2)
                if bridge:call(exe,"inspect-bridge-race",p,"admitted" if winner==0 else "cancel")
                elif intervention:call(exe,"inspect-intervention",p,"committed" if winner==0 else "cancel")
                elif causal:call(exe,"inspect-causal-race",p,"environment" if winner==0 else "cancel")
                elif connected:call(exe,"inspect-connected",p,"arrival" if winner==0 else "cancel")
            finally:
                for w in workers:
                    if w.poll() is None: w.kill();w.wait()
    print(("FE-048 native bridge admission/cancellation" if bridge else "FE-046 atomic intervention/cancellation" if intervention else "FE-045 environmental publication/cancellation" if causal else "FE-044 connected arrival/cancellation" if connected else "FE-024 concurrent distinct producer receipts")+", one CAS winner, pre-CAS process loss, superseded attribution PASS")

def fe050_race(exe, prefix, operation, competitor):
    with tempfile.TemporaryDirectory() as tmp:
        seed=pathlib.Path(tmp)/"seed"
        call(exe,"init-chronological",seed,prefix,operation)
        for interrupted in (-1,3):
            p=pathlib.Path(tmp)/str(interrupted);shutil.copytree(seed,p)
            previous=(p/"authority"/"head").read_bytes()
            workers=[subprocess.Popen([str(exe),"race",str(p),mode,name,str(stage)])
                     for mode,name,stage in ((operation,"first",interrupted),(competitor,"second",-1))]
            try:
                deadline=time.monotonic()+90
                while not all((p/name/"ready").exists() for name in ("first","second")):
                    assert time.monotonic()<deadline and all(w.poll() is None for w in workers),"FE-050 producer barrier"
                    time.sleep(.01)
                receipts=[decode(p/name/"attempt") for name in ("first","second")]
                assert receipts[0][0]==receipts[1][0] and receipts[0][0][1]==previous and receipts[0][1]!=receipts[1][1]
                (p/"release").touch()
                status=[w.wait(timeout=60) for w in workers]
                assert (status==[71,0] if interrupted==3 else sorted(status)==[0,3]),status
                winner=status.index(0)
                assert (p/"authority"/"head").read_bytes()==receipts[winner][1][1]
                for i,name in enumerate(("first","second")):call(exe,"inspect",p,name,0 if i==winner else 2)
                call(exe,"inspect-fe050",p,operation,"committed" if winner==0 else "competitor")
            finally:
                for w in workers:
                    if w.poll() is None:w.kill();w.wait()
    print(f"FE-050 {operation} versus {competitor}: one CAS winner and pre-CAS loss PASS")

if __name__ == "__main__":
    if len(sys.argv)==4 and sys.argv[1]=="--fe056":
        exe=pathlib.Path(sys.argv[2]).resolve();prefix=pathlib.Path(sys.argv[3]).resolve()
        chronological(exe,prefix,("geological-integrated-new",))
        fe050_race(exe,prefix,"geological-integrated-new","bridge-cancel")
        sys.exit(0)
    if len(sys.argv)==4 and sys.argv[1]=="--fe055":
        exe=pathlib.Path(sys.argv[2]).resolve();prefix=pathlib.Path(sys.argv[3]).resolve()
        chronological(exe,prefix,("bridge-dry",))
        fe050_race(exe,prefix,"bridge-dry","bridge-rewet")
        sys.exit(0)
    if len(sys.argv)==4 and sys.argv[1]=="--fe054":
        exe=pathlib.Path(sys.argv[2]).resolve();prefix=pathlib.Path(sys.argv[3]).resolve()
        chronological(exe,prefix,("geological-multi",))
        fe050_race(exe,prefix,"geological-multi","geological-custody-hazard")
        sys.exit(0)
    if len(sys.argv)==4 and sys.argv[1]=="--fe053":
        exe=pathlib.Path(sys.argv[2]).resolve();prefix=pathlib.Path(sys.argv[3]).resolve()
        chronological(exe,prefix,("geological-custody",))
        fe050_race(exe,prefix,"geological-custody","geological-custody-hazard")
        sys.exit(0)
    if len(sys.argv)==4 and sys.argv[1]=="--fe052":
        exe=pathlib.Path(sys.argv[2]).resolve();prefix=pathlib.Path(sys.argv[3]).resolve()
        chronological(exe,prefix,("geological-integrated",))
        fe050_race(exe,prefix,"geological-integrated","bridge-cancel")
        sys.exit(0)
    if len(sys.argv)==5 and sys.argv[1]=="--fe050":
        exe=pathlib.Path(sys.argv[2]).resolve()
        for prefix,op,other in ((sys.argv[3],"bridge-fluid-tick","bridge-cancel"),(sys.argv[4],"geological-batch","geological-hazard")):
            prefix=pathlib.Path(prefix).resolve()
            chronological(exe,prefix,(op,))
            fe050_race(exe,prefix,op,other)
        sys.exit(0)
    if len(sys.argv)==4 and sys.argv[1]=="--bridge-race":
        concurrent(pathlib.Path(sys.argv[2]).resolve(),pathlib.Path(sys.argv[3]).resolve(),True,False,False,True)
        sys.exit(0)
    if len(sys.argv)==4 and sys.argv[1]=="--intervention-race":
        concurrent(pathlib.Path(sys.argv[2]).resolve(),pathlib.Path(sys.argv[3]).resolve(),True,False,True)
        sys.exit(0)
    if len(sys.argv)==4 and sys.argv[1]=="--causal-race":
        concurrent(pathlib.Path(sys.argv[2]).resolve(),pathlib.Path(sys.argv[3]).resolve(),True,True)
        sys.exit(0)
    if len(sys.argv)==4 and sys.argv[1]=="--connected-race":
        concurrent(pathlib.Path(sys.argv[2]).resolve(),pathlib.Path(sys.argv[3]).resolve(),True)
        sys.exit(0)
    if len(sys.argv)==5 and sys.argv[1]=="--connected":
        exe=pathlib.Path(sys.argv[2]).resolve()
        chronological(exe,pathlib.Path(sys.argv[3]).resolve(),("connected-depart","connected-arrive","connected-cancel","affected-hub"))
        chronological(exe,pathlib.Path(sys.argv[4]).resolve(),("ordered-topology",))
        sys.exit(0)
    if len(sys.argv)==5 and sys.argv[1]=="--operation":
        chronological(pathlib.Path(sys.argv[2]).resolve(),pathlib.Path(sys.argv[3]).resolve(),(sys.argv[4],))
        sys.exit(0)
    if len(sys.argv) in (5,6,7,8,9,10,11,12) and sys.argv[1]=="--focused":
        exe=pathlib.Path(sys.argv[2]).resolve()
        main(exe)
        chronological(exe,pathlib.Path(sys.argv[3]).resolve(),("nutrition",))
        chronological(exe,pathlib.Path(sys.argv[4]).resolve(),("rescue",))
        if len(sys.argv)>=6:
            chronological(exe,pathlib.Path(sys.argv[5]).resolve(),("environment-certified",))
        if len(sys.argv)>=7:
            chronological(exe,pathlib.Path(sys.argv[6]).resolve(),("access",))
        if len(sys.argv)>=8:
            chronological(exe,pathlib.Path(sys.argv[7]).resolve(),("access-path",))
        if len(sys.argv)>=9:
            chronological(exe,pathlib.Path(sys.argv[8]).resolve(),("consolidation-mass",))
        if len(sys.argv)>=10:
            chronological(exe,pathlib.Path(sys.argv[9]).resolve(),("access-geometry",))
        if len(sys.argv)>=11:
            chronological(exe,pathlib.Path(sys.argv[10]).resolve(),("promote-geometry",))
        if len(sys.argv)>=12:
            chronological(exe,pathlib.Path(sys.argv[11]).resolve(),("hub-add","hub-remove"))
        sys.exit(0)
    exe=pathlib.Path(sys.argv[1]).resolve()
    main(exe)
    if len(sys.argv)>=3:
        prefix=pathlib.Path(sys.argv[2]).resolve()
        chronological(exe,prefix)
        concurrent(exe,prefix)
    if len(sys.argv)>=4:
        chronological(exe,pathlib.Path(sys.argv[3]).resolve(),("nutrition",))
    if len(sys.argv)>=5:
        chronological(exe,pathlib.Path(sys.argv[4]).resolve(),("rescue",))
    if len(sys.argv)>=6:
        chronological(exe,pathlib.Path(sys.argv[5]).resolve(),("environment-certified",))
    if len(sys.argv)>=7:
        chronological(exe,pathlib.Path(sys.argv[6]).resolve(),("access",))
    if len(sys.argv)>=8:
        chronological(exe,pathlib.Path(sys.argv[7]).resolve(),("access-path",))

    if len(sys.argv)>=9:
        chronological(exe,pathlib.Path(sys.argv[8]).resolve(),("consolidation-mass",))

    if len(sys.argv)>=10:
        chronological(exe,pathlib.Path(sys.argv[9]).resolve(),("access-geometry",))

    if len(sys.argv)>=11:
        chronological(exe,pathlib.Path(sys.argv[10]).resolve(),("promote-geometry",))

    if len(sys.argv)>=12:
        chronological(exe,pathlib.Path(sys.argv[11]).resolve(),("hub-add","hub-remove"))
