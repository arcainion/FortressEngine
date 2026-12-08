"""Exercise the new operational safety APIs through the actual native ABI."""
import ctypes as C, importlib.util, pathlib, struct, sys
root=pathlib.Path(__file__).parent
spec=importlib.util.spec_from_file_location('helpers',root/'fe317-compare-replay.py');h=importlib.util.module_from_spec(spec);spec.loader.exec_module(h)
lib=h.engine(sys.argv[1]);assert lib.df_feature_version()==151
class Impact(C.Structure):
    _fields_=[(n,C.c_uint32) for n in ('dependent_losses','workers_affected','rescue_assignments_lost','falling_items')]
class Loss(C.Structure):
    _fields_=[(n,C.c_uint32) for n in ('kind','worker','subject')]+[(n,C.c_int32) for n in ('x','y','z')]+[('progress',C.c_uint32)]
assert C.sizeof(Loss)==28 and C.sizeof(Impact)==16
lib.df_load.argtypes=[C.c_void_p,C.c_uint32];lib.df_load.restype=C.c_void_p
lib.df_preview_structural_reservation_losses.argtypes=[C.c_void_p,C.c_int32,C.c_int32,C.c_int32,C.POINTER(Impact),C.POINTER(Loss),C.c_int32];lib.df_preview_structural_reservation_losses.restype=C.c_int32
lib.df_preview_structural_deconstruction.argtypes=[C.c_void_p,C.c_int32,C.c_int32,C.c_int32,C.POINTER(Impact)];lib.df_preview_structural_deconstruction.restype=C.c_int32
lib.df_operational_guarded_deconstruction.argtypes=[C.c_void_p,C.c_int32,C.c_int32,C.c_int32];lib.df_operational_guarded_deconstruction.restype=C.c_int32
assert lib.df_operational_guarded_deconstruction(None,0,0,0)==-1

def snapshot(w):
    n=C.c_uint32();assert lib.df_save_size(w,C.byref(n))==0
    b=C.create_string_buffer(n.value);assert lib.df_save(w,b,n.value)==0;return b.raw

def prefix(name,tick):
    p=root/'stage364-fixtures'/name
    initial=p.with_suffix('.initial').read_bytes();journal=p.with_suffix('.journal').read_bytes()
    rows=[r for r in struct.iter_unpack('<Iiiii',journal[8:]) if r[0]<tick]
    return h.replay(lib,initial,(h.Command*len(rows))(*(h.Command(*r) for r in rows)),tick)

lib.df_enable_operational_demolition.argtypes=[C.c_void_p];lib.df_enable_operational_demolition.restype=C.c_int32
assert lib.df_enable_operational_demolition(None)==-1
for name,tick,expected in (
 ('operational_nutrition_losses',47,[(7,1,2,9),(7,2,3,9)]),
 ('operational_mixed_reservation_losses',47,[(6,3,3,1),(7,1,2,9)])):
    data=prefix(name,tick);w=lib.df_load(C.create_string_buffer(data),len(data));assert w
    try:
        assert lib.df_enable_operational_demolition(w)==0 and snapshot(w)==data
        impact=Impact();base=Impact();xyz=(7,7,5)
        assert lib.df_preview_structural_deconstruction(w,*xyz,C.byref(base))==0
        assert lib.df_preview_structural_reservation_losses(w,*xyz,C.byref(impact),None,0)==2
        assert bytes(impact)==bytes(base)
        rows=(Loss*2)();rows[0].kind=99
        assert lib.df_preview_structural_reservation_losses(w,*xyz,C.byref(impact),rows,1)==-1 and rows[0].kind==99
        assert lib.df_preview_structural_reservation_losses(w,*xyz,C.byref(impact),rows,2)==2
        observed=[(r.kind,r.worker,r.subject,r.progress) for r in rows]
        print(name,observed,flush=True)
        # Both drink IDs are uniquely reserved; allocation order can differ.
        if name=='operational_nutrition_losses':
            assert [(r.kind,r.worker,r.progress) for r in rows]==[(7,1,9),(7,2,9)] and {r.subject for r in rows}=={2,3}
        else: assert observed==expected
        assert all((r.x,r.y,r.z)==(8,7,5) for r in rows)
        assert lib.df_operational_guarded_deconstruction(w,*xyz)==-2 and snapshot(w)==data and lib.df_audit_logistics(w)==0
        print('exact records, no-copy short buffer, unchanged checkpoint and rejection PASS')
    finally:lib.df_destroy(w)
name='scheduled_operational_haul';data=(root/'stage364-fixtures'/(name+'.initial')).read_bytes();w=lib.df_load(C.create_string_buffer(data),len(data));assert w
try:
    assert struct.unpack_from('<I',data,4)[0]==104
    assert lib.df_enable_operational_demolition(w)==0
    active=snapshot(w);assert struct.unpack_from('<I',active,4)[0]==106
    assert lib.df_enable_operational_demolition(w)==0 and snapshot(w)==active
    c=lib.df_load(C.create_string_buffer(active),len(active));assert c
    try: assert snapshot(c)==active
    finally: lib.df_destroy(c)
    print('envelope 104 -> 106 activation and byte-identical native reload PASS')
finally:lib.df_destroy(w)
