"""Native consumer: activation prerequisite, idempotence, canonical bytes, bad inner version."""
import ctypes as C, importlib.util, struct, sys
from pathlib import Path
root=Path(__file__).parent
spec=importlib.util.spec_from_file_location('helpers',root/'fe317-compare-replay.py')
h=importlib.util.module_from_spec(spec);spec.loader.exec_module(h)
lib=h.engine(sys.argv[1]);assert lib.df_feature_version()==156
for name in ('df_enable_impact_recovery','df_enable_fatal_recovery','df_enable_hazard_evacuation'):
    f=getattr(lib,name);f.argtypes=[C.c_void_p];f.restype=C.c_int32
lib.df_load.argtypes=[C.c_void_p,C.c_uint32];lib.df_load.restype=C.c_void_p
lib.df_journal_begin.argtypes=[C.c_void_p];lib.df_journal_begin.restype=C.c_int32
lib.df_journal_count.argtypes=[C.c_void_p];lib.df_journal_count.restype=C.c_int32
lib.df_copy_evacuation_route.argtypes=[C.c_void_p,C.c_uint32,C.c_void_p,C.c_int32];lib.df_copy_evacuation_route.restype=C.c_int32
assert lib.df_enable_impact_recovery(None)==-1
def load(b): return lib.df_load(C.create_string_buffer(bytes(b)),len(b))
def save(w):
    n=C.c_uint32();assert lib.df_save_size(w,C.byref(n))==0
    out=C.create_string_buffer(n.value);assert lib.df_save(w,out,n.value)==0
    return out.raw
def checksum(b):
    h=2166136261
    for v in b:h=((h^v)*16777619)&0xffffffff
    return h
b=(root/'stage368-fixtures/hazard_route_midpoint.expected').read_bytes()
w=load(b);assert w
try:
    # Feature 155 midpoint lacks fatal-recovery activation.
    assert lib.df_enable_impact_recovery(w)==-2 and save(w)==b
    assert lib.df_journal_begin(w)==0 and lib.df_enable_fatal_recovery(w)==0
    assert lib.df_enable_impact_recovery(w)==0 and lib.df_enable_impact_recovery(w)==0
    assert lib.df_journal_count(w)==2
    cp=save(w);assert struct.unpack_from('<I',cp,4)[0]==111 and lib.df_copy_evacuation_route(w,1,None,0)==2
    q=load(cp);assert q
    try: assert save(q)==cp and lib.df_audit_logistics(q)==0
    finally: lib.df_destroy(q)
finally:lib.df_destroy(w)
bad=bytearray(b);struct.pack_into('<I',bad,4,111);struct.pack_into('<I',bad,len(bad)-4,checksum(bad[:-4]));assert not load(bad)
for name in ('impact_persisted_evacuation','impact_fatal_demolition','impact_surviving_demolition','integrated_bank_bridge_smelting','impact_recovery_activation'):
    b=(root/'stage369-fixtures'/f'{name}.expected').read_bytes();w=load(b);assert w
    try:
        assert save(w)==b and lib.df_audit_logistics(w)==0 and lib.df_enable_impact_recovery(w)==0
        if name=='impact_persisted_evacuation':assert lib.df_copy_evacuation_route(w,1,None,0)==0
    finally:lib.df_destroy(w)
print('Feature 156 ABI 1: null/prerequisite rejection, two journal activations, idempotence, live route preserved at activation, missing-fatal envelope 111 rejected (valid checksum), five final fixtures canonical PASS')
