"""Compare identical sparse legacy-envelope checkpoints with actual feature 146/147 libraries.
The source fixture's 103->102 wrapper conversion is only for read-only comparison.
"""
import ctypes as C
from pathlib import Path
import struct, sys, time, statistics
raw=bytearray((Path(__file__).parent/'stage360-fixtures/indexed_sparse_history.expected').read_bytes())
assert struct.unpack_from('<I',raw,4)[0]==103
struct.pack_into('<I',raw,4,102)
checksum=2166136261
for v in raw[:-4]: checksum=((checksum^v)*16777619)&0xffffffff
struct.pack_into('<I',raw,len(raw)-4,checksum)
off=16+24*struct.unpack_from('<I',raw,12)[0]
count=struct.unpack_from('<I',raw,off+12)[0]
assert count==32770
site=struct.unpack_from('<iii',raw,off+20+28*(count-1)+8)
class Event(C.Structure):
    _fields_=[(k,C.c_uint32) for k in ('tick','kind')]+[(k,C.c_int32) for k in ('x','y','z','recipe','uid')]
expected=[bytes(raw[off+20+28*i:off+48+28*i]) for i in range(count) if struct.unpack_from('<iii',raw,off+28+28*i)==site]
assert len(expected)==4
for file,feature in zip(sys.argv[1:],[146,147]):
    lib=C.CDLL(str(Path(file).resolve()));assert lib.df_feature_version()==feature
    lib.df_load.argtypes=[C.c_void_p,C.c_uint32];lib.df_load.restype=C.c_void_p
    lib.df_destroy.argtypes=[C.c_void_p];lib.df_destroy.restype=None
    page=lib.df_page_structural_site_history;page.argtypes=[C.c_void_p,C.c_int32,C.c_int32,C.c_int32,C.c_uint32,C.POINTER(Event),C.c_int32,C.POINTER(C.c_uint32),C.POINTER(C.c_uint32)];page.restype=C.c_int32
    w=lib.df_load(C.create_string_buffer(bytes(raw)),len(raw));assert w
    arr=(Event*4)();nxt=C.c_uint32();omitted=C.c_uint32()
    def query(): return page(w,*site,0,arr,4,C.byref(nxt),C.byref(omitted))
    try:
        t=time.perf_counter_ns();n=query();cold=(time.perf_counter_ns()-t)/1000
        assert n==4 and bytes(arr)==b''.join(expected) and nxt.value==count and omitted.value==0
        samples=[]
        for _ in range(5):
            t=time.perf_counter_ns()
            for __ in range(2000): query()
            samples.append((time.perf_counter_ns()-t)/2000/1000)
        assert bytes(arr)==b''.join(expected)
        print(f'feature {feature}: cold first query {cold:.3f} us; median warm query {statistics.median(samples):.3f} us; 5 x 2000 calls incl ctypes; samples {samples}')
    finally:lib.df_destroy(w)
