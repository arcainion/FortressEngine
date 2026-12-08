#!/usr/bin/env python3
"""Run normal scheduler ticks starting at the exact capacity release checkpoint."""
import ctypes as C, struct, sys, importlib.util
from pathlib import Path
root=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('helper',root/'fe317-compare-replay.py');h=importlib.util.module_from_spec(spec);spec.loader.exec_module(h)
lib=h.engine(sys.argv[1]);lib.df_load.argtypes=[C.c_void_p,C.c_uint32];lib.df_load.restype=C.c_void_p
lib.df_step.argtypes=[C.c_void_p,C.c_uint32];lib.df_step.restype=C.c_int32
lib.df_journal_begin.argtypes=[C.c_void_p];lib.df_journal_begin.restype=C.c_int32
lib.df_journal_count.argtypes=[C.c_void_p];lib.df_journal_count.restype=C.c_int32
lib.df_journal_copy.argtypes=[C.c_void_p,C.POINTER(h.Command),C.c_int32];lib.df_journal_copy.restype=C.c_int32

def save(w):
    n=C.c_uint32();assert lib.df_save_size(w,C.byref(n))==0
    b=C.create_string_buffer(n.value);assert lib.df_save(w,b,n.value)==0;return b.raw

def state(b):
    assert struct.unpack_from('<I',b,4)[0]==153
    off=16+12*struct.unpack_from('<I',b,12)[0]+28+24
    off+=4+8*struct.unpack_from('<I',b,off)[0]+12
    wall,face,far,k1,k2,worker,progress,*route=struct.unpack_from('<11i',b,off)
    mask=struct.unpack_from('<I',b,off+44)[0];n=struct.unpack_from('<I',b,off+64)[0]
    return wall,face,far,tuple(route),mask,n

p=root/'stage441/fixtures/capacity_release.expected';initial=p.read_bytes();w=lib.df_load(initial,len(initial));assert w
try:
    assert lib.df_journal_begin(w)==0
    print('initial',state(initial),flush=True);assert state(initial)[-1]==14
    pub=False;full=False
    for elapsed in range(1,351):
        assert lib.df_step(w,1)==0 and lib.df_audit_logistics(w)==0
        b=save(w);s=state(b);r=lib.df_load(b,len(b));assert r and save(r)==b;lib.df_destroy(r)
        if not pub and s[0]>=0:print('autonomous publication',elapsed,s,flush=True);pub=True
        if s[-1]==16:print('capacity refilled',elapsed,s,flush=True);full=True;break
    print('result',pub,full,'elapsed',elapsed,flush=True)
    if not (pub and full):sys.exit(2)
    tick=struct.unpack_from('<I',(p.with_suffix('.journal')).read_bytes())[0]+elapsed
    n=lib.df_journal_count(w);cmds=(h.Command*n)();assert lib.df_journal_copy(w,cmds,n)==n
    assert h.replay(lib,initial,cmds,tick)==b
    out=p.with_name('capacity_resume.initial');out.write_bytes(initial);out.with_suffix('.expected').write_bytes(b);out.with_suffix('.journal').write_bytes(struct.pack('<II',tick,n)+bytes(cmds));print('checkpoint and replay PASS')
finally:lib.df_destroy(w)
