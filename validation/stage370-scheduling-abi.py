"""Exercise feature 157 using the actual shared-library C ABI."""
import ctypes as C, importlib.util, struct, sys
from pathlib import Path
root=Path(__file__).parent
spec=importlib.util.spec_from_file_location('helpers',root/'fe317-compare-replay.py');h=importlib.util.module_from_spec(spec);spec.loader.exec_module(h)
lib=h.engine(sys.argv[1]);assert lib.df_feature_version()==157
for name in ('df_enable_scheduling_closure','df_journal_begin','df_journal_count'):
    f=getattr(lib,name);f.argtypes=[C.c_void_p];f.restype=C.c_int32
lib.df_load.argtypes=[C.c_void_p,C.c_uint32];lib.df_load.restype=C.c_void_p
assert lib.df_enable_scheduling_closure(None)==-1
def load(b):return lib.df_load(C.create_string_buffer(bytes(b)),len(b))
def save(w):
    n=C.c_uint32();assert lib.df_save_size(w,C.byref(n))==0
    out=C.create_string_buffer(n.value);assert lib.df_save(w,out,n.value)==0
    return out.raw
def checksum(b):
    n=2166136261
    for v in b:n=((n^v)*16777619)&0xffffffff
    return n
b=(root/'stage368-fixtures/hazard_route_midpoint.expected').read_bytes();w=load(b);assert w
try:assert lib.df_enable_scheduling_closure(w)==-2 and save(w)==b
finally:lib.df_destroy(w)
b=(root/'stage369-fixtures/impact_recovery_activation.expected').read_bytes();w=load(b);assert w
try:
    assert lib.df_journal_begin(w)==0 and lib.df_enable_scheduling_closure(w)==0 and lib.df_enable_scheduling_closure(w)==0 and lib.df_journal_count(w)==1
    cp=save(w);assert struct.unpack_from('<I',cp,4)[0]==112 and struct.unpack_from('<I',cp,16)[0]==0xffffffff
    q=load(cp);assert q
    try:assert save(q)==cp and lib.df_audit_logistics(q)==0
    finally:lib.df_destroy(q)
finally:lib.df_destroy(w)
bad=bytearray(cp);struct.pack_into('<I',bad,16,0xfffffffe);struct.pack_into('<I',bad,len(bad)-4,checksum(bad[:-4]));assert not load(bad)
for source in sorted((root/'stage370-fixtures').glob('*.expected')):
    b=source.read_bytes();w=load(b);assert w,source
    try:assert save(w)==b and lib.df_audit_logistics(w)==0 and lib.df_enable_scheduling_closure(w)==0,source
    finally:lib.df_destroy(w)
    print(source.name,'canonical load and audit PASS')
print('Prerequisite, idempotence, cursor sentinel, checksum-valid invalid cursor rejection PASS')
