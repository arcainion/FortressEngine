import ctypes as c,sys
lib=c.CDLL(sys.argv[1])
I=c.c_int32;P=c.c_void_p;U=c.c_uint32
class Config(c.Structure):_fields_=[('width',U),('height',U),('levels',U),('dwarves',U),('seed',U)]
class Point(c.Structure):_fields_=[('x',I),('y',I),('z',I)]
def bind(name,rest,*args):
 f=getattr(lib,name);f.restype=rest;f.argtypes=list(args);return f
assert bind('df_abi_version',U)()==1 and bind('df_feature_version',U)()>=225
create=bind('df_create',P,c.POINTER(Config));destroy=bind('df_destroy',None,P)
group=bind('df_abandon_structural_construction_group',I,P,c.POINTER(Point),I)
w=create(c.byref(Config(8,8,8,1,42)));assert w
try:
 points=(Point*2)(Point(1,1,4),Point(2,1,4))
 assert group(None,points,2)==-1
 assert group(w,None,2)==-1 and group(w,points,0)==-1 and group(w,points,33)==-1
 assert group(w,points,2)==-2
 print('PUBLIC_GROUP_ABI_PASS feature>=225 abi=1 negative input contract')
finally:destroy(w)

# Exercise successful public calls on the actual shared library, without
# including engine.cpp or accessing internal world state.
class Command(c.Structure):_fields_=[('tick',U),('kind',I),('a',I),('b',I),('c',I)]
assert c.sizeof(Point)==12 and c.sizeof(Command)==20
wall=bind('df_designate_structural_wall',I,P,I,I,I,I)
prov=bind('df_get_construction_provenance',I,P,I,I,I,c.POINTER(I),c.POINTER(I))
audit=bind('df_audit_logistics',I,P)
begin=bind('df_journal_begin',I,P)
count=bind('df_journal_count',I,P)
copy=bind('df_journal_copy',I,P,c.POINTER(Command),I)
size=bind('df_save_size',I,P,c.POINTER(U))
save=bind('df_save',I,P,P,U)
replay=bind('df_replay',P,P,U,c.POINTER(Command),I,U)
load=bind('df_load',P,P,U)
def snapshot(w):
 n=U();assert size(w,c.byref(n))==0
 b=c.create_string_buffer(n.value);assert save(w,b,n.value)==0
 return b.raw
def state(w,p):
 r=I();u=I();s=prov(w,p.x,p.y,p.z,c.byref(r),c.byref(u))
 return s,r.value,u.value
w=create(c.byref(Config(16,16,8,3,42)));assert w
try:
 for name in ["df_enable_populated_structural","df_enable_incremental_structural","df_enable_localized_structural","df_enable_structural_cooldown","df_enable_burial","df_enable_burial_survival","df_enable_rescue","df_enable_rescue_pathfinding","df_enable_concurrent_rescue","df_enable_persistent_rescue","df_enable_adaptive_rescue","df_enable_structural_evacuation","df_enable_structural_hauling","df_enable_structural_nutrition","df_enable_destructible_stockpiles","df_enable_dynamic_construction_staging","df_enable_resilient_logistics","df_enable_logistics_audit","df_enable_surface_navigation","df_enable_surface_gravity","df_enable_foundation_support","df_enable_support_graph","df_enable_structural_debris","df_enable_surface_debris","df_enable_debris_impact","df_enable_built_kit_provenance","df_enable_staircase_support","df_enable_unrestricted_hydrology","df_enable_flooded_debris_impact","df_enable_hydraulic_debris_burial","df_enable_extended_hydraulic_displacement","df_enable_emergency_access","df_enable_corridor_access","df_enable_general_access","df_enable_cost_aware_access","df_enable_persistent_access","df_enable_dynamic_access","df_enable_fair_access","df_enable_durable_access","df_enable_immediate_access","df_enable_managed_access","df_enable_cooled_access","df_enable_adaptive_access","df_enable_reactive_access","df_enable_precise_access","df_enable_vertical_access","df_enable_stacked_access","df_enable_mixed_level_access","df_enable_extended_approach","df_enable_complete_prefix_access","df_enable_indexed_prefix_access","df_enable_stair_reconstruction","df_enable_reconstruction_policy","df_enable_general_reconstruction","df_enable_structural_history"]: assert bind(name,I,P)(w)==0,name
 sites=(Point*2)(Point(5,5,4),Point(10,5,4))
 for p in sites:
  assert wall(w,p.x,p.y,p.z,4)==0
  assert state(w,p)==(1,7,0)
 before=snapshot(w);assert begin(w)==0
 duplicate=(Point*2)(sites[0],sites[0])
 assert group(w,duplicate,2)==-1 and count(w)==0 and snapshot(w)==before
 assert group(w,sites,2)==0 and count(w)==3 and audit(w)==0
 assert all(state(w,p)==(0,0,0) for p in sites)
 j=(Command*3)();assert copy(w,j,3)==3
 assert [(v.tick,v.kind,v.a,v.b,v.c) for v in j]==[(0,208,2,0,0),(0,209,1109,0,0),(0,209,1114,0,0)]
 after=snapshot(w)
 q=replay(c.create_string_buffer(before),len(before),j,3,0);assert q
 try:assert snapshot(q)==after and audit(q)==0
 finally:destroy(q)
 q=load(c.create_string_buffer(after),len(after));assert q
 try:assert snapshot(q)==after and audit(q)==0
 finally:destroy(q)
 print('PUBLIC_GROUP_POSITIVE_ABI_PASS two sites, exact frame, rollback, replay and roundtrip')
finally:destroy(w)
