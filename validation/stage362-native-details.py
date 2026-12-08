"""Actual native ABI check and controlled occupied-target rejection microbenchmark."""
import ctypes as C, importlib.util, pathlib, sys, time, statistics, struct
root=pathlib.Path(__file__).parent
spec=importlib.util.spec_from_file_location('helpers',root/'fe317-compare-replay.py');h=importlib.util.module_from_spec(spec);spec.loader.exec_module(h)
lib=h.engine(sys.argv[1]);assert lib.df_feature_version()==149
class Impact(C.Structure):
    _fields_=[(name,C.c_uint32) for name in ('dependent_losses','workers_affected','rescue_assignments_lost','falling_items')]
class Detail(C.Structure):
    _fields_=[('kind',C.c_uint32)]+[(name,C.c_int32) for name in ('id','x','y','z','to_x','to_y','to_z')]
class Event(C.Structure):
    _fields_=[('tick',C.c_uint32),('kind',C.c_uint32)]+[(name,C.c_int32) for name in ('x','y','z','recipe','uid')]
assert C.sizeof(Detail)==32 and C.sizeof(Impact)==16 and C.sizeof(Event)==28
lib.df_load.argtypes=[C.c_void_p,C.c_uint32];lib.df_load.restype=C.c_void_p
lib.df_preview_structural_deconstruction_details.argtypes=[C.c_void_p,C.c_int32,C.c_int32,C.c_int32,C.POINTER(Impact),C.POINTER(Detail),C.c_int32];lib.df_preview_structural_deconstruction_details.restype=C.c_int32
lib.df_preview_structural_deconstruction.argtypes=[C.c_void_p,C.c_int32,C.c_int32,C.c_int32,C.POINTER(Impact)];lib.df_preview_structural_deconstruction.restype=C.c_int32
lib.df_deconstruct_structural_construction.argtypes=[C.c_void_p,C.c_int32,C.c_int32,C.c_int32];lib.df_deconstruct_structural_construction.restype=C.c_int32
lib.df_enable_structural_history_causes.argtypes=[C.c_void_p];lib.df_enable_structural_history_causes.restype=C.c_int32
lib.df_copy_structural_history.argtypes=[C.c_void_p,C.POINTER(Event),C.c_int32,C.POINTER(C.c_uint32)];lib.df_copy_structural_history.restype=C.c_int32
assert lib.df_enable_structural_history_causes(None)==-1

def load(data):
    w=lib.df_load(C.create_string_buffer(data),len(data));assert w;return w

def snap(w):
    size=C.c_uint32();assert lib.df_save_size(w,C.byref(size))==0
    b=C.create_string_buffer(size.value);assert lib.df_save(w,b,size.value)==0;return b.raw

def query(w,x,y,z):
    impact=Impact();count=lib.df_preview_structural_deconstruction_details(w,x,y,z,C.byref(impact),None,0);assert count>=0
    rows=(Detail*count)();assert lib.df_preview_structural_deconstruction_details(w,x,y,z,C.byref(impact),rows,count)==count
    aggregate=Impact();assert lib.df_preview_structural_deconstruction(w,x,y,z,C.byref(aggregate))==0 and bytes(aggregate)==bytes(impact)
    return impact,rows

fixture=root/'stage362-fixtures'/'hazard_dependent_impact.initial';data=fixture.read_bytes();w=load(data)
try:
    impact,rows=query(w,7,7,4)
    assert (impact.dependent_losses,impact.workers_affected,impact.rescue_assignments_lost,impact.falling_items)==(1,1,0,1)
    assert [(r.kind,r.id,r.x,r.y,r.z,r.to_z) for r in rows]==[(1,2,7,7,5,5),(2,1,7,7,5,4),(3,2,7,7,5,4)]
    assert snap(w)==data
    print('Detailed native ABI: dependent floor UID 2, worker 1, falling kit UID 2; positions and counts PASS')
    # The reference explicitly performs the same canonical save/load work as the
    # previous preview rejection path; not a binary-to-binary version benchmark.
    impact=Impact()
    def early():
        assert lib.df_preview_structural_deconstruction(w,7,7,5,C.byref(impact))==-2
    def clone_reject():
        q=load(snap(w))
        try: assert lib.df_deconstruct_structural_construction(q,7,7,5)==-2
        finally: lib.df_destroy(q)
    vals=[[],[]]
    for _ in range(5):
        for j,(fn,n) in enumerate(((early,2000),(clone_reject,100))):
            t=time.perf_counter_ns()
            for i in range(n):fn()
            vals[j].append((time.perf_counter_ns()-t)/n/1000)
    print('Occupied rejection microbenchmark, fixture bytes',len(data),'microseconds/call, batches:',vals)
    print('Median early rejection vs reconstructed clone reference:',*[round(statistics.median(v),3) for v in vals])
    assert snap(w)==data
finally: lib.df_destroy(w)
for name in ('cause_foundation_history','hazard_dependent_impact','active_rescue_physical_foundation'):
    data=(root/'stage362-fixtures'/(name+'.expected')).read_bytes();w=load(data)
    try:
        omitted=C.c_uint32();n=lib.df_copy_structural_history(w,None,0,C.byref(omitted));assert n>0 and omitted.value==0
        records=(Event*n)();assert lib.df_copy_structural_history(w,records,n,C.byref(omitted))==n
        kinds=[r.kind for r in records];assert 9 in kinds and (6 in kinds if name=='hazard_dependent_impact' else 7 in kinds)
        print(name, 'history',n,'events; kinds',kinds,'PASS')
        assert snap(w)==data
    finally:lib.df_destroy(w)
