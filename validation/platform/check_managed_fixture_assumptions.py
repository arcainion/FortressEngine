"""Exercise the exact native fixture boundaries selected by the unexecuted Unity smoke.
This validates data assumptions, not the C# runtime or SnapshotChanged event.
"""
import ctypes as C, pathlib, struct, sys, importlib.util
root=pathlib.Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('helpers',root/'fe317-compare-replay.py');h=importlib.util.module_from_spec(spec);spec.loader.exec_module(h)
lib=h.engine(sys.argv[1]); assert lib.df_feature_version()==157
class Config(C.Structure):_fields_=[(k,C.c_int32) for k in ('width','height','levels','dwarves')]+[('seed',C.c_uint32)]
class Point(C.Structure):_fields_=[(k,C.c_int32) for k in ('x','y','z')]
class Event(C.Structure):_fields_=[('tick',C.c_uint32),('kind',C.c_uint32)]+[(k,C.c_int32) for k in ('x','y','z','recipe','uid')]
P=C.c_void_p; I=C.c_int32; U=C.c_uint32
for name,args in {'df_get_config':[P,C.POINTER(Config)],'df_get_construction_provenance':[P,I,I,I,C.POINTER(I),C.POINTER(I)],'df_operational_guarded_deconstruction':[P,I,I,I],'df_copy_evacuation_route':[P,U,C.POINTER(Point),I],'df_copy_demolition_jobs':[P,P,I],'df_copy_structural_history':[P,C.POINTER(Event),I,C.POINTER(U)],'df_copy_structural_site_history':[P,I,I,I,C.POINTER(Event),I,C.POINTER(U)],'df_page_structural_site_history':[P,I,I,I,U,C.POINTER(Event),I,C.POINTER(U),C.POINTER(U)]}.items():
 f=getattr(lib,name);f.argtypes=args;f.restype=I
lib.df_load.argtypes=[P,U];lib.df_load.restype=P

def load(b):
 w=lib.df_load(C.create_string_buffer(b),len(b));assert w;return w

def save(w):
 n=U();assert lib.df_save_size(w,C.byref(n))==0;b=C.create_string_buffer(n.value);assert lib.df_save(w,b,n.value)==0;return b.raw
p=root/'stage363-fixtures/operational_haul_protection.initial';b=p.read_bytes();j=p.with_suffix('.journal').read_bytes();tick,count=struct.unpack_from('<II',j);rows=list(struct.iter_unpack('<Iiiii',j[8:]));assert len(rows)==count and rows[-1][:2]==(tick,128)
commands=(h.Command*(count-1))(*(h.Command(*r) for r in rows[:-1]));before=h.replay(lib,b,commands,tick);w=load(before)
try:
 c=Config();assert lib.df_get_config(w,C.byref(c))==0;a=rows[-1][2];x,y,z=a%c.width,(a//c.width)%c.height,a//(c.width*c.height);r=I();uid=I();assert lib.df_get_construction_provenance(w,x,y,z,C.byref(r),C.byref(uid))==2 and uid.value==1
 assert lib.df_operational_guarded_deconstruction(w,x,y,z)==0 and save(w)==p.with_suffix('.expected').read_bytes()
 expected=save(w);assert lib.df_operational_guarded_deconstruction(w,x,y,z)<0 and save(w)==expected
 print('PASS guard fixture prefix, UID 1, target',x,y,z,'tick',tick,'success/rejection exact bytes (native only)')
finally:lib.df_destroy(w)
p=root/'stage368-fixtures/hazard_route_midpoint.expected';b=p.read_bytes();w=load(b)
try:
 c=Config();assert lib.df_get_config(w,C.byref(c))==0;total=0
 for worker in range(1,c.dwarves+1):
  n=lib.df_copy_evacuation_route(w,worker,None,0);assert n>=0
  if n:arr=(Point*n)();assert lib.df_copy_evacuation_route(w,worker,arr,n)==n;total+=n
 assert total>0 and save(w)==b;print('PASS route fixture with',total,'points; byte-identical read-only queries')
finally:lib.df_destroy(w)
p=root/'stage370-fixtures/closure_full_queue.expected';b=p.read_bytes();w=load(b)
try:
 assert lib.df_copy_demolition_jobs(w,None,0)==0;o=U();n=lib.df_copy_structural_history(w,None,0,C.byref(o));assert n>0;events=(Event*n)();assert lib.df_copy_structural_history(w,events,n,C.byref(o))==n
 e=events[0];args=(e.x,e.y,e.z);k=lib.df_copy_structural_site_history(w,*args,None,0,C.byref(o));assert k>0;site=(Event*k)();assert lib.df_copy_structural_site_history(w,*args,site,k,C.byref(o))==k
 buf=Event();cursor=0;pages=[]
 for i in range(n+1):
  nxt=U();z=lib.df_page_structural_site_history(w,*args,cursor,C.byref(buf),1,C.byref(nxt),C.byref(o));assert z in (0,1)
  if z==0:break
  assert nxt.value>cursor;cursor=nxt.value;pages.append(bytes(buf))
 assert b''.join(pages)==bytes(site) and save(w)==b
 print('PASS full-queue completion fixture;',n,'global history records;',k,'matching site records; exact pagination')
finally:lib.df_destroy(w)
