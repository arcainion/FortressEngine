"""Exercise the new production safety APIs through the actual native ABI."""
import ctypes as C, importlib.util, pathlib, struct, sys
root=pathlib.Path(__file__).parent
spec=importlib.util.spec_from_file_location('helpers',root/'fe317-compare-replay.py');h=importlib.util.module_from_spec(spec);spec.loader.exec_module(h)
lib=h.engine(sys.argv[1]);assert lib.df_feature_version()==152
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
    p=root/'stage365-fixtures'/name
    initial=p.with_suffix('.initial').read_bytes();journal=p.with_suffix('.journal').read_bytes()
    rows=[r for r in struct.iter_unpack('<Iiiii',journal[8:]) if r[0]<tick]
    return h.replay(lib,initial,(h.Command*len(rows))(*(h.Command(*r) for r in rows)),tick)

lib.df_enable_production_demolition.argtypes=[C.c_void_p];lib.df_enable_production_demolition.restype=C.c_int32
assert lib.df_enable_production_demolition(None)==-1
for name,tick,xyz,kinds,subjects in (
 ('production_smelting_guard',48,(7,7,5),[6,8],[2,3]),
 ('production_masonry_guard',48,(7,7,5),[6,8,8],[2,3,4]),
 ('production_pending_support_guard',59,(7,7,4),[6,9],[2,2])):
    data=prefix(name,tick);w=lib.df_load(C.create_string_buffer(data),len(data));assert w
    try:
        assert struct.unpack_from('<I',data,4)[0]==107
        assert lib.df_enable_production_demolition(w)==0 and snapshot(w)==data
        impact=Impact();n=lib.df_preview_structural_reservation_losses(w,*xyz,C.byref(impact),None,0);assert n==len(kinds),(name,n)
        rows=(Loss*n)();rows[0].kind=99
        assert lib.df_preview_structural_reservation_losses(w,*xyz,C.byref(impact),rows,n-1)==-1 and rows[0].kind==99
        assert lib.df_preview_structural_reservation_losses(w,*xyz,C.byref(impact),rows,n)==n
        assert [r.kind for r in rows]==kinds and sorted(r.subject for r in rows)==subjects
        assert len(set(r.worker for r in rows))==1
        assert not impact.dependent_losses and not impact.workers_affected and not impact.rescue_assignments_lost
        assert lib.df_operational_guarded_deconstruction(w,*xyz)==-2 and snapshot(w)==data
        print(name,[(r.kind,r.worker,r.subject,r.progress) for r in rows], 'exact records, short buffer and unchanged rejection PASS')
    finally:lib.df_destroy(w)
print('native ABI 1, feature 152; production activation and 28-byte record checks PASS')
