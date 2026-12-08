"""Validate the additive ABI against actual saved jobs and site-history records."""
import ctypes as C
from pathlib import Path
import struct,sys
lib=C.CDLL(str(Path(sys.argv[1]).resolve()))
class Job(C.Structure):
    _fields_=[(k,C.c_int32) for k in ('x','y','z','recipe','uid')]+[(k,C.c_uint32) for k in ('worker','progress')]
class Event(C.Structure):
    _fields_=[(k,C.c_uint32) for k in ('tick','kind')]+[(k,C.c_int32) for k in ('x','y','z','recipe','uid')]
assert C.sizeof(Job)==C.sizeof(Event)==28
lib.df_load.argtypes=[C.c_void_p,C.c_uint32];lib.df_load.restype=C.c_void_p
lib.df_destroy.argtypes=[C.c_void_p];lib.df_destroy.restype=None
lib.df_copy_demolition_jobs.argtypes=[C.c_void_p,C.POINTER(Job),C.c_int32];lib.df_copy_demolition_jobs.restype=C.c_int32
lib.df_copy_structural_site_history.argtypes=[C.c_void_p,C.c_int32,C.c_int32,C.c_int32,C.POINTER(Event),C.c_int32,C.POINTER(C.c_uint32)];lib.df_copy_structural_site_history.restype=C.c_int32
for name in ('df_queue_structural_demolition','df_cancel_structural_demolition'):
    fn=getattr(lib,name);fn.argtypes=[C.c_void_p,C.c_int32,C.c_int32,C.c_int32];fn.restype=C.c_int32;assert fn(None,0,0,0)==-1
lib.df_enable_scheduled_demolition.argtypes=[C.c_void_p];lib.df_enable_scheduled_demolition.restype=C.c_int32
assert lib.df_enable_scheduled_demolition(None)==-1
root=Path(__file__).parent/'stage358-fixtures'
for path in sorted(root.glob('*.expected')):
    raw=path.read_bytes();magic,version,inner,count=struct.unpack_from('<4I',raw);assert magic==0x46534644 and version==101
    w=lib.df_load(C.create_string_buffer(raw),len(raw));assert w
    try:
        assert lib.df_copy_demolition_jobs(w,None,0)==count
        jobs=(Job*count)();assert lib.df_copy_demolition_jobs(w,jobs,count)==count
        if count:
            assert lib.df_copy_demolition_jobs(w,jobs,count-1)==-1
            assert path.stem.startswith('scheduled_bridge')
            for i,j in enumerate(jobs):
                tile,recipe,uid,worker,progress,face=struct.unpack_from('<6I',raw,16+24*i)
                assert (j.x,j.y,j.z)==(tile%16,(tile//16)%16,tile//256)
                assert (j.recipe,j.uid,j.worker,j.progress)==(recipe,uid,worker,progress)
        nested=16+24*count;_,v,_,events,omitted=struct.unpack_from('<5I',raw,nested);assert v==100
        bysite={}
        for i in range(events):
            event=raw[nested+20+28*i:nested+48+28*i]
            _,_,x,y,z,_,_=struct.unpack('<IIiiiii',event);bysite.setdefault((x,y,z),[]).append(event)
        for site,records in bysite.items():
            dropped=C.c_uint32();n=lib.df_copy_structural_site_history(w,*site,None,0,C.byref(dropped));assert n==len(records) and dropped.value==omitted
            result=(Event*n)();assert lib.df_copy_structural_site_history(w,*site,result,n,C.byref(dropped))==n and bytes(result)==b''.join(records)
            assert lib.df_copy_structural_site_history(w,*site,result,n-1,C.byref(dropped))==-1
        print(f'{path.stem}: {count} jobs, {len(bysite)} history sites, ABI exact PASS')
    finally: lib.df_destroy(w)
raw=(root/'scheduled_wall_cancel_resume.initial').read_bytes();w=lib.df_load(C.create_string_buffer(raw),len(raw));assert w
try:
    assert lib.df_copy_demolition_jobs(w,None,0)==-2 and lib.df_enable_scheduled_demolition(w)==-2
finally:lib.df_destroy(w)
print('Disabled mode rejects schedule activation without structural history PASS')
