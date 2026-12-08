"""Independent ctypes inspection of a persisted evacuation route."""
import ctypes as C, importlib.util, struct, sys
from pathlib import Path
root=Path(__file__).parent
spec=importlib.util.spec_from_file_location('helpers',root/'fe317-compare-replay.py')
h=importlib.util.module_from_spec(spec);spec.loader.exec_module(h)
lib=h.engine(sys.argv[1]);assert lib.df_feature_version()==155
class Point(C.Structure): _fields_=[('x',C.c_int32),('y',C.c_int32),('z',C.c_int32)]
assert C.sizeof(Point)==12
lib.df_load.argtypes=[C.c_void_p,C.c_uint32];lib.df_load.restype=C.c_void_p
lib.df_copy_evacuation_route.argtypes=[C.c_void_p,C.c_uint32,C.POINTER(Point),C.c_int32];lib.df_copy_evacuation_route.restype=C.c_int32
lib.df_enable_hazard_evacuation.argtypes=[C.c_void_p];lib.df_enable_hazard_evacuation.restype=C.c_int32
assert lib.df_enable_hazard_evacuation(None)==-1
b=(root/'stage368-fixtures/hazard_route_midpoint.expected').read_bytes()
magic,version,inner,count,id,n,*_=struct.unpack_from('<8I',b);assert version==110 and count==1 and id==1 and n==2
world=lib.df_load(C.create_string_buffer(b),len(b));assert world
try:
    assert lib.df_copy_evacuation_route(world,1,None,0)==2
    rows=(Point*2)();assert lib.df_copy_evacuation_route(world,1,rows,2)==2
    expected=struct.unpack_from('<2I',b,24)
    assert tuple(p.x+16*(p.y+16*p.z) for p in rows)==expected
    sentinel=Point(999,998,997);assert lib.df_copy_evacuation_route(world,1,C.byref(sentinel),1)==-1 and sentinel.x==999
    assert lib.df_copy_evacuation_route(world,0,None,0)==-1 and lib.df_copy_evacuation_route(world,2,None,0)==0
    assert lib.df_copy_evacuation_route(world,1,None,1)==-1 and lib.df_enable_hazard_evacuation(world)==0
    size=C.c_uint32();assert lib.df_save_size(world,C.byref(size))==0;out=C.create_string_buffer(size.value);assert lib.df_save(world,out,size.value)==0 and out.raw==b
    print('12-byte point ABI, exact remaining route',[(p.x,p.y,p.z) for p in rows],'; insufficient capacity, invalid worker, idempotent activation, canonical bytes PASS')
finally: lib.df_destroy(world)
