"""Feature226 independent C ABI consumer; uses only exported shared-library calls."""
import ctypes as C,sys,struct
L=C.CDLL(sys.argv[1])
P=C.c_void_p;I=C.c_int32;U=C.c_uint32;UP=C.POINTER(U)
class Config(C.Structure):_fields_=[('width',I),('height',I),('levels',I),('dwarves',I),('seed',U)]
class Command(C.Structure):_fields_=[('tick',U),('kind',I),('a',I),('b',I),('c',I)]
def bind(n,r,*a):
 f=getattr(L,n);f.restype=r;f.argtypes=a;return f
assert bind('df_feature_version',U)()>=226 and bind('df_abi_version',U)()==1
create=bind('df_create',P,C.POINTER(Config));destroy=bind('df_destroy',None,P)
enable=bind('df_enable_construction_projects',I,P);mode=bind('df_get_construction_projects_enabled',I,P)
blueprint=bind('df_designate_construction_blueprint',I,P,U,UP,UP,I,UP,I,UP)
activate=bind('df_activate_construction_project',I,P,U);complete=bind('df_complete_construction_project',I,P,U);cancel=bind('df_cancel_construction_project',I,P,U)
ids=bind('df_copy_construction_projects',I,P,UP,I);info=bind('df_copy_construction_project_info',I,P,U,UP,I);members=bind('df_copy_construction_project_members',I,P,U,I,UP,I)
size=bind('df_save_size',I,P,UP);save=bind('df_save',I,P,P,U);load=bind('df_load',P,P,U)
begin=bind('df_journal_begin',I,P);jc=bind('df_journal_count',I,P);copy=bind('df_journal_copy',I,P,C.POINTER(Command),I);replay=bind('df_replay',P,P,U,C.POINTER(Command),I,U)
step=bind('df_step',I,P,U);audit=bind('df_audit_logistics',I,P);supply=bind('df_supply_structural_item',I,P,I,I,I,I)
def snap(w):
 n=U();assert size(w,C.byref(n))==0;b=C.create_string_buffer(n.value);assert save(w,b,n.value)==0;return b.raw
def get(w,id):
 b=(U*7)();assert info(w,id,None,0)==7 and info(w,id,b,7)==7;return list(b)
def arr(*values):return (U*len(values))(*values)
w=create(C.byref(Config(16,16,8,4,42)));assert w
try:
 origin=snap(w);assert begin(w)==0 and mode(w)==0 and enable(w)==-2 and enable(None)==-1
 for name in ["df_enable_populated_structural","df_enable_incremental_structural","df_enable_localized_structural","df_enable_structural_cooldown","df_enable_burial","df_enable_burial_survival","df_enable_rescue","df_enable_rescue_pathfinding","df_enable_concurrent_rescue","df_enable_persistent_rescue","df_enable_adaptive_rescue","df_enable_structural_evacuation","df_enable_structural_hauling","df_enable_structural_nutrition","df_enable_destructible_stockpiles","df_enable_dynamic_construction_staging","df_enable_resilient_logistics","df_enable_logistics_audit","df_enable_surface_navigation","df_enable_surface_gravity","df_enable_foundation_support","df_enable_support_graph","df_enable_structural_debris","df_enable_surface_debris","df_enable_debris_impact","df_enable_built_kit_provenance","df_enable_staircase_support","df_enable_unrestricted_hydrology","df_enable_flooded_debris_impact","df_enable_hydraulic_debris_burial","df_enable_extended_hydraulic_displacement","df_enable_emergency_access","df_enable_corridor_access","df_enable_general_access","df_enable_cost_aware_access","df_enable_persistent_access","df_enable_dynamic_access","df_enable_fair_access","df_enable_durable_access","df_enable_immediate_access","df_enable_managed_access","df_enable_cooled_access","df_enable_adaptive_access","df_enable_reactive_access","df_enable_precise_access","df_enable_vertical_access","df_enable_stacked_access","df_enable_mixed_level_access","df_enable_extended_approach","df_enable_complete_prefix_access","df_enable_indexed_prefix_access","df_enable_stair_reconstruction","df_enable_reconstruction_policy","df_enable_general_reconstruction"]:assert bind(name,I,P)(w)==0,name
 assert bind('df_enable_strict_repair_claims',I,P)(w)==0 and bind('df_enable_fair_construction_scheduling',I,P)(w)==0
 assert enable(w)==0 and enable(w)==0 and mode(w)==1 and ids(w,None,0)==0
 z=4; a=z*256+7*16+7;b=z*256+7*16+11;c=z*256+11*16+7
 ident=U(999);before=snap(w);n=jc(w)
 assert blueprint(w,1,arr(a,b),arr(a+1,a+1),2,None,0,C.byref(ident))==-1 and ident.value==999 and snap(w)==before and jc(w)==n
 assert blueprint(w,1,arr(b,a),arr(b+1,a+1),2,None,0,C.byref(ident))==0 and ident.value==1
 other=U();assert blueprint(w,9,arr(c),arr(c+1),1,arr(1),1,C.byref(other))==0 and other.value==2
 buf=arr(99,99);assert ids(w,None,0)==2 and ids(w,buf,1)==-1 and list(buf)==[99,99] and ids(w,buf,2)==2 and list(buf)==[1,2]
 assert members(w,1,0,buf,2)==2 and list(buf)==[a,b] and members(w,2,1,buf,2)==1 and buf[0]==1
 assert get(w,1)==[1,1,0,2,0,0,1] and get(w,2)==[2,9,0,1,0,1,0]
 before=snap(w);n=jc(w);assert activate(w,2)==-2 and complete(w,1)==-2 and info(w,1,buf,2)==-1 and snap(w)==before and jc(w)==n
 assert cancel(w,2)==0 and get(w,2)==[2,9,3,1,0,1,0]
 assert activate(w,1)==0 and supply(w,4,1,1,z)==0 and supply(w,4,1,2,z)==0
 ticks=0
 for _ in range(500):
  if get(w,1)[4]==2:break
  assert step(w,1)==0 and audit(w)==0;ticks+=1
 assert get(w,1)[4]==2 and complete(w,1)==0 and get(w,1)==[1,1,2,2,2,0,0] and cancel(w,1)==-2
 final=snap(w);assert struct.unpack_from('<I',final,4)[0]==173
 q=load(C.create_string_buffer(final),len(final));assert q
 try:assert snap(q)==final and get(q,1)==get(w,1)
 finally:destroy(q)
 n=jc(w);commands=(Command*n)();assert copy(w,commands,n)==n
 q=replay(C.create_string_buffer(origin),len(origin),commands,n,ticks);assert q
 try:assert snap(q)==final
 finally:destroy(q)
 print('PASS Stage579 public ABI feature'+str(bind('df_feature_version',U)())+' exports=9 lifecycle=PASS buffers=PASS checkpoint_replay=PASS tick='+str(ticks))
finally:destroy(w)
