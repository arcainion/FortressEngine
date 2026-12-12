import ctypes as c,sys
lib=c.CDLL(sys.argv[1])
I=c.c_int32;P=c.c_void_p;U=c.c_uint32
class Config(c.Structure):_fields_=[('width',U),('height',U),('levels',U),('dwarves',U),('seed',U)]
class Point(c.Structure):_fields_=[('x',I),('y',I),('z',I)]
def bind(name,rest,*args):
 f=getattr(lib,name);f.restype=rest;f.argtypes=list(args);return f
assert bind('df_abi_version',U)()==1 and bind('df_feature_version',U)()==224
create=bind('df_create',P,c.POINTER(Config));destroy=bind('df_destroy',None,P)
group=bind('df_abandon_structural_construction_group',I,P,c.POINTER(Point),I)
w=create(c.byref(Config(8,8,8,1,42)));assert w
try:
 points=(Point*2)(Point(1,1,4),Point(2,1,4))
 assert group(None,points,2)==-1
 assert group(w,None,2)==-1 and group(w,points,0)==-1 and group(w,points,33)==-1
 assert group(w,points,2)==-2
 print('PUBLIC_GROUP_ABI_PASS feature=224 abi=1 negative input contract')
finally:destroy(w)
