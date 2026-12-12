"""Independent runtime consumer of the actual shared library, no internal C++ types."""
import ctypes as C, sys
L=C.CDLL(sys.argv[1])
P=C.c_void_p; I=C.c_int32; U=C.c_uint64
class Config(C.Structure): _fields_=[('width',I),('height',I),('levels',I),('dwarves',I),('seed',C.c_uint32)]
def bind(name, ret, *args):
 f=getattr(L,name);f.argtypes=args;f.restype=ret;return f
assert bind('df_abi_version',I)()==1 and bind('df_feature_version',I)()==225
create=bind('df_create',P,C.POINTER(Config));destroy=bind('df_destroy',None,P)
query=bind('df_get_structural_overload',I,P,C.POINTER(I),C.POINTER(I),C.POINTER(U))
apply=bind('df_apply_structural_overload',I,P,I,I)
get_auto=bind('df_get_automatic_overload',I,P)
set_auto=bind('df_set_automatic_overload',I,P,I)
prov=bind('df_get_construction_provenance',I,P,I,I,I,C.POINTER(I),C.POINTER(I))
step=bind('df_step',I,P,C.c_uint32)
supply=bind('df_supply_structural_item',I,P,I,I,I,I)
wall=bind('df_designate_structural_wall',I,P,I,I,I,I)
audit=bind('df_audit_logistics',I,P)
w=create(C.byref(Config(8,8,8,1,42)));assert w
try:
 assert get_auto(w)==0 and set_auto(w,1)==-2 and set_auto(w,2)==-1
 t=I(19);uid=I(20);e=U(21);assert query(w,C.byref(t),C.byref(uid),C.byref(e))==-2 and (t.value,uid.value,e.value)==(19,20,21)
 for name in ["df_enable_populated_structural","df_enable_incremental_structural","df_enable_localized_structural","df_enable_structural_cooldown","df_enable_burial","df_enable_burial_survival","df_enable_rescue","df_enable_rescue_pathfinding","df_enable_concurrent_rescue","df_enable_persistent_rescue","df_enable_adaptive_rescue","df_enable_structural_evacuation","df_enable_structural_hauling","df_enable_structural_nutrition","df_enable_destructible_stockpiles","df_enable_dynamic_construction_staging","df_enable_resilient_logistics","df_enable_logistics_audit","df_enable_surface_navigation","df_enable_surface_gravity","df_enable_foundation_support","df_enable_support_graph","df_enable_structural_debris","df_enable_surface_debris","df_enable_debris_impact","df_enable_built_kit_provenance","df_enable_staircase_support","df_enable_unrestricted_hydrology","df_enable_flooded_debris_impact","df_enable_hydraulic_debris_burial","df_enable_extended_hydraulic_displacement","df_enable_emergency_access","df_enable_corridor_access","df_enable_general_access","df_enable_cost_aware_access","df_enable_persistent_access","df_enable_dynamic_access","df_enable_fair_access","df_enable_durable_access","df_enable_immediate_access","df_enable_managed_access","df_enable_cooled_access","df_enable_adaptive_access","df_enable_reactive_access","df_enable_precise_access","df_enable_vertical_access","df_enable_stacked_access","df_enable_mixed_level_access","df_enable_extended_approach","df_enable_complete_prefix_access","df_enable_indexed_prefix_access","df_enable_stair_reconstruction","df_enable_reconstruction_policy","df_enable_general_reconstruction"]: assert bind(name,I,P)(w)==0,name
 assert query(w,C.byref(t),C.byref(uid),C.byref(e))==0 and (t.value,uid.value,e.value)==(-1,0,0)
 assert set_auto(w,1)==0 and get_auto(w)==1 and set_auto(w,0)==0 and get_auto(w)==0
 z=4
 assert wall(w,1,1,z,4)==0 and supply(w,4,0,0,z)==0
 r=I();k=I()
 for i in range(400):
  if prov(w,1,1,z,C.byref(r),C.byref(k))==2:break
  assert step(w,1)==0 and audit(w)==0
 assert (r.value,k.value)==(7,1) and prov(w,1,1,z,C.byref(r),C.byref(k))==2
 for _ in range(5):assert supply(w,7,1,1,z+1)==0
 assert query(w,C.byref(t),C.byref(uid),C.byref(e))==0 and (t.value,uid.value)==(z*64+9,1) and e.value>=29
 assert apply(w,t.value,uid.value+1)==-2 and apply(w,t.value,uid.value)==0
 assert prov(w,1,1,z,C.byref(r),C.byref(k))==3 and (r.value,k.value)==(7,1) and audit(w)==0
 assert apply(w,t.value,uid.value)==-2
 print('PASS Stage516 actual shared-library overload ABI and automatic opt-in')
finally:destroy(w)
