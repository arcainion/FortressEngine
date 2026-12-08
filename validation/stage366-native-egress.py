"""Independent C ABI consumer: opt-in access loss records and nonmutating guard."""
import ctypes as C, importlib.util, pathlib, struct, sys
root=pathlib.Path(__file__).parent
spec=importlib.util.spec_from_file_location('helpers',root/'fe317-compare-replay.py');h=importlib.util.module_from_spec(spec);spec.loader.exec_module(h)
lib=h.engine(sys.argv[1]);assert lib.df_feature_version()==153
class Impact(C.Structure):
    _fields_=[(n,C.c_uint32) for n in ('dependent_losses','workers_affected','rescue_assignments_lost','falling_items')]
class Loss(C.Structure):
    _fields_=[(n,C.c_uint32) for n in ('kind','worker','subject')]+[(n,C.c_int32) for n in ('x','y','z')]+[('progress',C.c_uint32)]
assert C.sizeof(Loss)==28 and C.sizeof(Impact)==16
lib.df_load.argtypes=[C.c_void_p,C.c_uint32];lib.df_load.restype=C.c_void_p
lib.df_enable_egress_demolition.argtypes=[C.c_void_p];lib.df_enable_egress_demolition.restype=C.c_int32
lib.df_preview_structural_reservation_losses.argtypes=[C.c_void_p,C.c_int32,C.c_int32,C.c_int32,C.POINTER(Impact),C.POINTER(Loss),C.c_int32];lib.df_preview_structural_reservation_losses.restype=C.c_int32
lib.df_operational_guarded_deconstruction.argtypes=[C.c_void_p,C.c_int32,C.c_int32,C.c_int32];lib.df_operational_guarded_deconstruction.restype=C.c_int32
assert lib.df_enable_egress_demolition(None)==-1

def snap(w):
    n=C.c_uint32();assert lib.df_save_size(w,C.byref(n))==0
    b=C.create_string_buffer(n.value);assert lib.df_save(w,b,n.value)==0;return b.raw

for name,expected in [('egress_peers_services',[(10,1,2,6,7,5),(10,2,1,8,7,5),(11,1,1141,4,7,4),(12,2,1401,8,7,5)]),('egress_single_service',[(11,1,1141,4,7,4)]),('egress_scheduled_service',[(11,1,1141,4,7,4)])]:
    cp=(root/'stage366-fixtures'/f'{name}.initial').read_bytes();w=lib.df_load(cp,len(cp));assert w
    try:
        imp=Impact();assert lib.df_preview_structural_reservation_losses(w,7,7,5,C.byref(imp),None,0)==0
        assert lib.df_enable_egress_demolition(w)==0
        after=snap(w);assert struct.unpack_from('<I',after,4)[0]==108
        assert lib.df_enable_egress_demolition(w)==0 and snap(w)==after
        count=len(expected);assert lib.df_preview_structural_reservation_losses(w,7,7,5,C.byref(imp),None,0)==count
        rows=(Loss*count)();assert lib.df_preview_structural_reservation_losses(w,7,7,5,C.byref(imp),rows,count)==count
        assert [(r.kind,r.worker,r.subject,r.x,r.y,r.z) for r in rows]==expected
        assert all(r.progress==0 for r in rows) and not any((imp.dependent_losses,imp.workers_affected,imp.rescue_assignments_lost))
        sentinel=(Loss*1)();sentinel[0].kind=99
        assert lib.df_preview_structural_reservation_losses(w,7,7,5,C.byref(imp),sentinel,count-1 if count==1 else 1)==-1 and sentinel[0].kind==99
        assert lib.df_operational_guarded_deconstruction(w,7,7,5)==-2 and snap(w)==after
        print(name, 'ABI access records, short buffer, idempotence, rejected checkpoint PASS',flush=True)
    finally:lib.df_destroy(w)
