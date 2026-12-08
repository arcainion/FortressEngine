#!/usr/bin/env python3
"""Execute selected fixture triples in isolated processes with bounded per-fixture timeout."""
import ctypes as C, concurrent.futures as F, importlib.util, os, struct, subprocess, sys
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def one(libpath, rel):
    spec=importlib.util.spec_from_file_location('helpers',root/'fe317-compare-replay.py');h=importlib.util.module_from_spec(spec);spec.loader.exec_module(h)
    lib=h.engine(libpath);assert lib.df_feature_version()==188
    src=root/rel;initial=src.read_bytes();expected=src.with_suffix('.expected').read_bytes();j=src.with_suffix('.journal').read_bytes();tick,n=struct.unpack_from('<II',j);assert len(j)==8+n*20
    cmds=(h.Command*n)(*(h.Command(*r) for r in struct.iter_unpack('<Iiiii',j[8:])))
    assert h.replay(lib,initial,cmds,tick)==expected
    lib.df_load.argtypes=[C.c_void_p,C.c_uint32];lib.df_load.restype=C.c_void_p
    w=lib.df_load(expected,len(expected));assert w
    try:
        assert lib.df_audit_logistics(w)==0
        size=C.c_uint32();assert lib.df_save_size(w,C.byref(size))==0
        b=C.create_string_buffer(size.value);assert lib.df_save(w,b,size.value)==0 and b.raw==expected
    finally:lib.df_destroy(w)
    print('PASS '+rel,flush=True)
def run(lib,rel):
    try:
        r=subprocess.run([sys.executable,__file__,'--one',lib,rel],capture_output=True,text=True,timeout=25)
        return ('PASS '+rel) if r.returncode==0 else ('FAIL '+rel+' '+(r.stderr.strip().splitlines() or [''])[ -1])
    except subprocess.TimeoutExpired:return 'TIMEOUT '+rel
if __name__=='__main__':
    if sys.argv[1]=='--one':one(sys.argv[2],sys.argv[3])
    else:
        lib=str(Path(sys.argv[1]).resolve());paths=Path(sys.argv[2]).read_text().splitlines()
        with F.ThreadPoolExecutor(max_workers=6) as pool:
            fs=[pool.submit(run,lib,p) for p in paths]
            for f in F.as_completed(fs):print(f.result(),flush=True)
