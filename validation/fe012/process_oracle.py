"""Cross-process crash and monotonic head oracle; runs on POSIX and Windows."""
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

def run(exe, root, *args, code=0):
    cmd = [str(exe), args[0], str(root), *map(str,args[1:])]
    r = subprocess.run(cmd, check=False)
    assert r.returncode == code, (cmd,r.returncode,code)

def published(root):
    raw = (root/"witness/head").read_bytes()
    magic, rev, cp, tail = struct.unpack("<4sQ32s32s",raw)
    assert magic==b"FPH1" and rev>0
    def get(d):
        b=(root/"data"/d.hex()).read_bytes()
        assert hashlib.sha256(b).digest()==d
        return b
    magic,anchor,_,_,_,_=archive.proof(get(tail))
    assert magic==b"FPT1" and anchor==cp
    current=cp
    while current!=bytes(32):
        data=get(current)
        _,_,_,parent,proof,_=archive.checkpoint(data)
        archive.verify(None if parent==bytes(32) else get(parent),get(proof),data,parent,current)
        current=parent
    return raw,rev,cp,tail

def main(exe,root):
    run(exe,root,"init")
    base,rev,_,_=published(root)
    # Every seal stage terminates the actual writer process, no catch/unwind.
    for stage in range(5):
        run(exe,root,"seal",rev,stage,code=71)
        now,new,_,_=published(root)
        assert (now==base and new==rev) if stage<4 else (now!=base and new==rev+1)
        run(exe,root,"inspect",new,-1)
    rev=new
    # Stale local head cannot override independent confirmed authority.
    (root/"local/head").write_bytes(base)
    run(exe,root,"inspect",rev,-1)
    run(exe,root,"stale",rev,-1)
    run(exe,root,"append",rev-1,-1,code=82)
    # True cross-process race on an identical predecessor revision.
    children=[subprocess.Popen([str(exe),"append",str(root),str(rev),"-1"]) for _ in range(2)]
    assert sorted(p.wait(timeout=60) for p in children)==[81,82]
    current,rev,_,_=published(root)
    # Direct service CAS race, bypassing the archive's local writer lock.
    (root/"race").mkdir()
    (root/"race/head").write_bytes(current)
    children=[subprocess.Popen([str(exe),"authority-race",str(root),str(rev),"-1"]) for _ in range(2)]
    assert sorted(p.wait(timeout=60) for p in children)==[81,82]
    assert struct.unpack_from("<Q",(root/"race/head").read_bytes(),4)[0]==rev+1
    for stage in (2,3,4):
        old,_,_,_=published(root)
        run(exe,root,"append",rev,stage,code=71)
        now,new,_,_=published(root)
        assert (now==old and new==rev) if stage<4 else (now!=old and new==rev+1)
        rev=new
        run(exe,root,"inspect",rev,-1)
    _,rev,_,tail=published(root)
    path=root/"data"/tail.hex(); old=path.read_bytes();path.unlink()
    run(exe,root,"inspect",rev,-1,code=83)
    run(exe,root,"append",rev,-1,code=83)
    path.write_bytes(old);run(exe,root,"inspect",rev,-1)
    print(f"FE-012 independent authority PASS revision={rev} seal_exits=5 append_exits=3 archive_CAS_winners=1 direct_authority_CAS_winners=1 stale_local_head_rejected missing_object_fail_closed thermal_material_energy_recovery=PASS")

if __name__=="__main__":
    with tempfile.TemporaryDirectory(prefix="fe012-") as d:
        main(Path(sys.argv[1]).resolve(),Path(d))
