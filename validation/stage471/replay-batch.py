#!/usr/bin/env python3
"""Execute selected fixture triples in isolated processes with bounded per-fixture timeout."""
import argparse, ctypes as C, concurrent.futures as F, importlib.util, struct, subprocess, sys
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def one(libpath, rel):
    if not __debug__: raise RuntimeError("replay assertions require Python without -O")
    spec=importlib.util.spec_from_file_location('helpers',root/'fe317-compare-replay.py');h=importlib.util.module_from_spec(spec);spec.loader.exec_module(h)
    lib=h.engine(libpath);assert lib.df_feature_version()>=225, 'requires native feature >=225'
    src=root/rel;initial=src.read_bytes();expected=src.with_suffix('.expected').read_bytes();j=src.with_suffix('.journal').read_bytes();tick,n=struct.unpack_from('<II',j);assert len(j)==8+n*20
    cmds=(h.Command*n)(*(h.Command(*r) for r in struct.iter_unpack('<Iiiii',j[8:])))
    assert h.replay(lib,initial,cmds,tick)==expected, 'historical replay bytes differ'
    lib.df_load.argtypes=[C.c_void_p,C.c_uint32];lib.df_load.restype=C.c_void_p
    w=lib.df_load(expected,len(expected));assert w, 'historical checkpoint rejected'
    try:
        assert lib.df_audit_logistics(w)==0, 'historical checkpoint logistics audit failed'
        size=C.c_uint32();assert lib.df_save_size(w,C.byref(size))==0
        b=C.create_string_buffer(size.value);assert lib.df_save(w,b,size.value)==0 and b.raw==expected, 'historical checkpoint roundtrip bytes differ'
    finally:lib.df_destroy(w)
    print('PASS '+rel,flush=True)
def run(lib,rel,timeout):
    try:
        r=subprocess.run([sys.executable,__file__,'--one',lib,rel],capture_output=True,text=True,timeout=timeout)
        return ('PASS '+rel) if r.returncode==0 and r.stdout.splitlines()==['PASS '+rel] else ('FAIL '+rel+' '+(r.stderr.strip().splitlines() or ['missing exact PASS marker or nonzero exit'])[ -1])
    except subprocess.TimeoutExpired:return 'TIMEOUT '+rel
if __name__=='__main__':
    if sys.argv[1]=='--one':one(sys.argv[2],sys.argv[3])
    else:
        parser=argparse.ArgumentParser(description=__doc__)
        parser.add_argument('library');parser.add_argument('paths');parser.add_argument('--timeout',type=float,default=25);parser.add_argument('--jobs',type=int,default=4)
        a=parser.parse_args();lib=str(Path(a.library).resolve());paths=Path(a.paths).read_text().splitlines()
        known={str(p.relative_to(root)) for p in root.rglob('*.initial')}
        if a.timeout<=0 or a.jobs<1 or not paths or len(paths)!=len(set(paths)) or not set(paths)<=known: parser.error('invalid timeout, jobs, or fixture list')
        with F.ThreadPoolExecutor(max_workers=a.jobs) as pool:
            fs=[pool.submit(run,lib,p,a.timeout) for p in paths]
            failures=0
            for f in F.as_completed(fs):
                result=f.result();print(result,flush=True);failures+=not result.startswith('PASS ')
        sys.exit(1 if failures else 0)
