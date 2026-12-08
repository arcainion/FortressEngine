"""Exercise the new operational safety APIs through the actual native ABI."""
import ctypes as C, importlib.util, pathlib, struct, sys
root=pathlib.Path(__file__).parent
spec=importlib.util.spec_from_file_location('helpers',root/'fe317-compare-replay.py');h=importlib.util.module_from_spec(spec);spec.loader.exec_module(h)
lib=h.engine(sys.argv[1]);assert lib.df_feature_version()==150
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
    p=root/'stage363-fixtures'/name
    initial=p.with_suffix('.initial').read_bytes();journal=p.with_suffix('.journal').read_bytes()
    rows=[r for r in struct.iter_unpack('<Iiiii',journal[8:]) if r[0]<tick]
    return h.replay(lib,initial,(h.Command*len(rows))(*(h.Command(*r) for r in rows)),tick)

for name,tick,xyz,expected in (
    ('operational_active_rescue',316,(16,14,5),(5,2,1,14,14,4)),
    ('operational_haul_protection',48,(7,7,5),(6,2,2,8,7,5))):
    data=prefix(name,tick);w=lib.df_load(C.create_string_buffer(data),len(data));assert w
    try:
        impact=Impact();baseline=Impact();assert lib.df_preview_structural_deconstruction(w,*xyz,C.byref(baseline))==0
        assert lib.df_preview_structural_reservation_losses(w,*xyz,C.byref(impact),None,0)==1
        assert bytes(impact)==bytes(baseline)
        row=Loss();assert lib.df_preview_structural_reservation_losses(w,*xyz,C.byref(impact),C.byref(row),1)==1
        assert (row.kind,row.worker,row.subject,row.x,row.y,row.z)==expected
        sentinel=Loss();sentinel.kind=99;assert lib.df_preview_structural_reservation_losses(w,*xyz,C.byref(impact),C.byref(sentinel),0)==-1 and sentinel.kind==99
        assert lib.df_operational_guarded_deconstruction(w,*xyz)==-2 and snapshot(w)==data and lib.df_audit_logistics(w)==0
        print(name,tick,'loss',expected,'progress/state',row.progress,'aggregate unchanged; rejection byte-identical PASS')
    finally:lib.df_destroy(w)
# At tick 51 the haul is complete, but the accepted journal command at tick 51
# has not been applied in this prefix. Verify the guard records exactly its result.
name='operational_haul_protection';data=prefix(name,51);w=lib.df_load(C.create_string_buffer(data),len(data));assert w
try:
    impact=Impact();assert lib.df_preview_structural_reservation_losses(w,7,7,5,C.byref(impact),None,0)==0
    assert lib.df_operational_guarded_deconstruction(w,7,7,5)==0
    assert snapshot(w)==(root/'stage363-fixtures'/(name+'.expected')).read_bytes()
    print('Post-delivery native guarded demolition equals expected checkpoint PASS')
finally:lib.df_destroy(w)
