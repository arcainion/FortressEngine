"""Independent feature227 actual shared-library consumer."""
import ctypes as C,sys,struct
L=C.CDLL(sys.argv[1])
P=C.c_void_p;I=C.c_int32;U=C.c_uint32;UP=C.POINTER(U)
class Config(C.Structure):_fields_=[('width',I),('height',I),('levels',I),('dwarves',I),('seed',U)]
class Command(C.Structure):_fields_=[('tick',U),('kind',I),('a',I),('b',I),('c',I)]
def bind(n,r,*a):
 f=getattr(L,n);f.restype=r;f.argtypes=a;return f
assert bind('df_feature_version',U)()>=227 and bind('df_abi_version',U)()==1
create=bind('df_create',P,C.POINTER(Config));destroy=bind('df_destroy',None,P)
enable=bind('df_enable_construction_projects',I,P)
typed=bind('df_designate_typed_construction_blueprint',I,P,U,UP,UP,UP,I,UP,I,UP)
recipes=bind('df_copy_construction_project_recipes',I,P,U,UP,I)
estimate=bind('df_copy_construction_project_estimate',I,P,U,UP,I)
members=bind('df_copy_construction_project_members',I,P,U,I,UP,I)
info=bind('df_copy_construction_project_info',I,P,U,UP,I)
activate=bind('df_activate_construction_project',I,P,U);complete=bind('df_complete_construction_project',I,P,U);cancel=bind('df_cancel_construction_project',I,P,U)
size=bind('df_save_size',I,P,UP);save=bind('df_save',I,P,P,U);load=bind('df_load',P,P,U)
begin=bind('df_journal_begin',I,P);jc=bind('df_journal_count',I,P);copy=bind('df_journal_copy',I,P,C.POINTER(Command),I);replay=bind('df_replay',P,P,U,C.POINTER(Command),I,U)
step=bind('df_step',I,P,U);audit=bind('df_audit_logistics',I,P);supply=bind('df_supply_structural_item',I,P,I,I,I,I)
def arr(*v):return (U*len(v))(*v)
def snap(w):
 n=U();assert size(w,C.byref(n))==0;b=C.create_string_buffer(n.value);assert save(w,b,n.value)==0;return b.raw
def get(w,id):
 b=arr(*([0]*7));assert info(w,id,b,7)==7;return list(b)
def read(w,id):
 r=arr(*([99]*8));e=arr(99,99);t=arr(*([99]*8))
 assert recipes(w,id,None,0)==8 and estimate(w,id,None,0)==2
 assert recipes(w,id,r,7)==-1 and list(r)==[99]*8
 assert estimate(w,id,e,1)==-1 and list(e)==[99,99]
 assert recipes(w,id,r,8)==8 and list(r)==list(range(7,15))
 assert estimate(w,id,e,2)==2 and list(e)==[8,200]
 assert members(w,id,0,t,8)==8 and list(t)==[2379,2383,2387,2391,2395,2429,2433,2437]
w=create(C.byref(Config(24,24,8,8,42)));assert w
try:
 origin=snap(w);assert begin(w)==0
 t=arr(2437,2433,2429,2395,2391,2387,2383,2379);s=arr(*(v+1 for v in t));k=arr(*range(14,6,-1));ident=U(999)
 assert typed(w,1,t,s,k,8,None,0,C.byref(ident))==-2 and ident.value==999
 for name in ["df_enable_populated_structural","df_enable_incremental_structural","df_enable_localized_structural","df_enable_structural_cooldown","df_enable_burial","df_enable_burial_survival","df_enable_rescue","df_enable_rescue_pathfinding","df_enable_concurrent_rescue","df_enable_persistent_rescue","df_enable_adaptive_rescue","df_enable_structural_evacuation","df_enable_structural_hauling","df_enable_structural_nutrition","df_enable_destructible_stockpiles","df_enable_dynamic_construction_staging","df_enable_resilient_logistics","df_enable_logistics_audit","df_enable_surface_navigation","df_enable_surface_gravity","df_enable_foundation_support","df_enable_support_graph","df_enable_structural_debris","df_enable_surface_debris","df_enable_debris_impact","df_enable_built_kit_provenance","df_enable_staircase_support","df_enable_unrestricted_hydrology","df_enable_flooded_debris_impact","df_enable_hydraulic_debris_burial","df_enable_extended_hydraulic_displacement","df_enable_emergency_access","df_enable_corridor_access","df_enable_general_access","df_enable_cost_aware_access","df_enable_persistent_access","df_enable_dynamic_access","df_enable_fair_access","df_enable_durable_access","df_enable_immediate_access","df_enable_managed_access","df_enable_cooled_access","df_enable_adaptive_access","df_enable_reactive_access","df_enable_precise_access","df_enable_vertical_access","df_enable_stacked_access","df_enable_mixed_level_access","df_enable_extended_approach","df_enable_complete_prefix_access","df_enable_indexed_prefix_access","df_enable_stair_reconstruction","df_enable_reconstruction_policy","df_enable_general_reconstruction"]:assert bind(name,I,P)(w)==0,name
 for name in ['df_enable_structural_history','df_enable_strict_repair_claims','df_enable_fair_construction_scheduling']:assert bind(name,I,P)(w)==0,name
 assert enable(w)==0
 before=snap(w);n=jc(w);bad=arr(*k);bad[0]=15
 assert typed(w,1,t,s,bad,8,None,0,C.byref(ident))==-1 and ident.value==999
 assert typed(w,1,t,s,None,8,None,0,C.byref(ident))==-1 and ident.value==999
 assert typed(w,1,t,s,k,33,None,0,C.byref(ident))==-1 and ident.value==999
 assert snap(w)==before and jc(w)==n
 assert typed(w,1,t,s,k,8,None,0,C.byref(ident))==0 and ident.value==1
 read(w,1);assert get(w,1)==[1,1,0,8,0,0,1]
 for i in range(8):assert supply(w,4,1+i%4,1+i//4,4)==0
 assert step(w,12)==0 and get(w,1)[4]==0 and activate(w,1)==0
 ticks=12;partial=False
 for _ in range(1200):
  live=get(w,1)[4]
  if live==8:break
  if live and not partial:
   before=snap(w);assert cancel(w,1)==-2 and complete(w,1)==-2 and snap(w)==before;partial=True
  assert step(w,1)==0 and audit(w)==0;ticks+=1
 assert partial and get(w,1)[4]==8 and complete(w,1)==0
 read(w,1);assert get(w,1)==[1,1,2,8,8,0,0]
 final=snap(w);assert struct.unpack_from('<I',final,4)[0]==173 and struct.unpack_from('<I',final,16)[0]==2
 q=load(C.create_string_buffer(final),len(final));assert q
 try:read(q,1);assert snap(q)==final
 finally:destroy(q)
 n=jc(w);commands=(Command*n)();assert copy(w,commands,n)==n
 q=replay(C.create_string_buffer(origin),len(origin),commands,n,ticks);assert q
 try:read(q,1);assert snap(q)==final
 finally:destroy(q)
 print('PASS Stage582 typed public ABI recipes=8 nominal_kits=8 nominal_work=200 partial=PASS buffers=PASS checkpoint_replay=PASS tick='+str(ticks))
finally:destroy(w)
