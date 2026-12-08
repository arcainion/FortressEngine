"""Compare paginated output with exact serialized ledger from the actual shared library."""
import ctypes as C
from pathlib import Path
import struct,sys
lib=C.CDLL(str(Path(sys.argv[1]).resolve()))
class Event(C.Structure):
    _fields_=[(k,C.c_uint32) for k in ('tick','kind')]+[(k,C.c_int32) for k in ('x','y','z','recipe','uid')]
assert C.sizeof(Event)==28
lib.df_load.argtypes=[C.c_void_p,C.c_uint32];lib.df_load.restype=C.c_void_p
lib.df_destroy.argtypes=[C.c_void_p];lib.df_destroy.restype=None
lib.df_enable_resilient_demolition.argtypes=[C.c_void_p];lib.df_enable_resilient_demolition.restype=C.c_int32
assert lib.df_enable_resilient_demolition(None)==-1
fn=lib.df_page_structural_site_history
fn.argtypes=[C.c_void_p,C.c_int32,C.c_int32,C.c_int32,C.c_uint32,C.POINTER(Event),C.c_int32,C.POINTER(C.c_uint32),C.POINTER(C.c_uint32)];fn.restype=C.c_int32
root=Path(__file__).parent
for p in sorted((root/'stage360-fixtures').glob('*.expected')):
    raw=p.read_bytes();magic,version,inner,jobs=struct.unpack_from('<4I',raw);assert magic==0x46534644 and version in (101,102,103)
    off=16+jobs*24;_,v,_,count,omitted=struct.unpack_from('<5I',raw,off);assert v==100
    bysite={}
    for i in range(count):
        record=raw[off+20+28*i:off+48+28*i];_,_,x,y,z,_,_=struct.unpack('<IIiiiii',record);bysite.setdefault((x,y,z),[]).append(record)
    w=lib.df_load(C.create_string_buffer(raw),len(raw));assert w
    try:
        for site,expected in bysite.items():
            for capacity in (1,2,7):
                arr=(Event*capacity)();cursor=0;actual=[];nxt=C.c_uint32();drop=C.c_uint32()
                while True:
                    n=fn(w,*site,cursor,arr,capacity,C.byref(nxt),C.byref(drop));assert 0<=n<=capacity and drop.value==omitted and cursor<=nxt.value<=count
                    if not n:assert nxt.value==count;break
                    assert nxt.value>cursor;actual.append(bytes(arr)[:n*28]);cursor=nxt.value
                assert b''.join(actual)==b''.join(expected)
                assert fn(w,*site,count+1,arr,capacity,C.byref(nxt),C.byref(drop))==-1
                assert fn(w,*site,0,arr,0,C.byref(nxt),C.byref(drop))==-1
        print(f'{p.stem}: {len(bysite)} sites, {count} events, page sizes 1/2/7 exact PASS')
    finally:lib.df_destroy(w)
