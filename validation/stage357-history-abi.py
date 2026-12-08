"""Inspect actual native ABI history records and compare to persisted little-endian records."""
import ctypes as C
from pathlib import Path
import sys, struct
lib=C.CDLL(str(Path(sys.argv[1]).resolve()))
class Event(C.Structure):
    _fields_=[('tick',C.c_uint32),('kind',C.c_uint32),('x',C.c_int32),('y',C.c_int32),('z',C.c_int32),('recipe',C.c_int32),('uid',C.c_int32)]
assert C.sizeof(Event)==28
lib.df_load.argtypes=[C.c_void_p,C.c_uint32];lib.df_load.restype=C.c_void_p
lib.df_destroy.argtypes=[C.c_void_p];lib.df_destroy.restype=None
lib.df_copy_structural_history.argtypes=[C.c_void_p,C.POINTER(Event),C.c_int32,C.POINTER(C.c_uint32)];lib.df_copy_structural_history.restype=C.c_int32
lib.df_enable_structural_history.argtypes=[C.c_void_p];lib.df_enable_structural_history.restype=C.c_int32
assert lib.df_enable_structural_history(None)==-1
for path in sorted((Path(__file__).parent/'stage357-fixtures').glob('*.expected')):
    raw=path.read_bytes();magic,version,inner,count,omitted=struct.unpack_from('<5I',raw);assert magic==0x46534644 and version==100
    for checkpoint,expected in ((path.with_suffix('.initial').read_bytes(),-2),(raw,count)):
        w=lib.df_load(C.create_string_buffer(checkpoint),len(checkpoint));assert w
        try:
            dropped=C.c_uint32();n=lib.df_copy_structural_history(w,None,0,C.byref(dropped));assert n==expected
            if expected>=0:
                events=(Event*n)();assert dropped.value==omitted and lib.df_copy_structural_history(w,events,n,C.byref(dropped))==n
                assert bytes(events)==raw[20:20+28*count]
                if n:assert lib.df_copy_structural_history(w,events,n-1,C.byref(dropped))==-1
        finally:lib.df_destroy(w)
    print(f'{path.stem}: {count} retained, {omitted} omitted; native ABI and legacy-mode rejection PASS')
