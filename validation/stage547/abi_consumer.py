"""Independent runtime probe for feature225 policy activation and save envelope."""
import ctypes as C,sys,struct
L=C.CDLL(sys.argv[1])
P=C.c_void_p;I=C.c_int32;U=C.c_uint32
class Config(C.Structure):_fields_=[('width',I),('height',I),('levels',I),('dwarves',I),('seed',U)]
def bind(name,ret,*args):
 f=getattr(L,name);f.restype=ret;f.argtypes=args;return f
assert bind('df_feature_version',U)()==225 and bind('df_abi_version',U)()==1
create=bind('df_create',P,C.POINTER(Config));destroy=bind('df_destroy',None,P)
enable=bind('df_enable_strict_repair_claims',I,P);mode=bind('df_get_strict_repair_claims',I,P)
claim=bind('df_get_strict_repair_claim',I,P,I,I,I,C.POINTER(I))
size=bind('df_save_size',I,P,C.POINTER(U));save=bind('df_save',I,P,P,U);load=bind('df_load',P,P,U)
w=create(C.byref(Config(8,8,8,3,42)));assert w
try:
 u=I(42);assert mode(None)==-1 and enable(None)==-1 and mode(w)==0 and enable(w)==-2
 assert claim(w,1,1,4,C.byref(u))==-2 and u.value==42
 for name in ["df_enable_populated_structural","df_enable_incremental_structural","df_enable_localized_structural","df_enable_structural_cooldown","df_enable_burial","df_enable_burial_survival","df_enable_rescue","df_enable_rescue_pathfinding","df_enable_concurrent_rescue","df_enable_persistent_rescue","df_enable_adaptive_rescue","df_enable_structural_evacuation","df_enable_structural_hauling","df_enable_structural_nutrition","df_enable_destructible_stockpiles","df_enable_dynamic_construction_staging","df_enable_resilient_logistics","df_enable_logistics_audit","df_enable_surface_navigation","df_enable_surface_gravity","df_enable_foundation_support","df_enable_support_graph","df_enable_structural_debris","df_enable_surface_debris","df_enable_debris_impact","df_enable_built_kit_provenance","df_enable_staircase_support","df_enable_unrestricted_hydrology","df_enable_flooded_debris_impact","df_enable_hydraulic_debris_burial","df_enable_extended_hydraulic_displacement","df_enable_emergency_access","df_enable_corridor_access","df_enable_general_access","df_enable_cost_aware_access","df_enable_persistent_access","df_enable_dynamic_access","df_enable_fair_access","df_enable_durable_access","df_enable_immediate_access","df_enable_managed_access","df_enable_cooled_access","df_enable_adaptive_access","df_enable_reactive_access","df_enable_precise_access","df_enable_vertical_access","df_enable_stacked_access","df_enable_mixed_level_access","df_enable_extended_approach","df_enable_complete_prefix_access","df_enable_indexed_prefix_access","df_enable_stair_reconstruction","df_enable_reconstruction_policy","df_enable_general_reconstruction"]: assert bind(name,I,P)(w)==0,name
 assert enable(w)==0 and enable(w)==0 and mode(w)==1
 assert claim(w,1,1,4,C.byref(u))==0 and u.value==0
 n=U();assert size(w,C.byref(n))==0
 b=C.create_string_buffer(n.value);assert save(w,b,n.value)==0 and struct.unpack_from('<I',b.raw,4)[0]==172
 q=load(b,n.value);assert q
 try:assert mode(q)==1 and claim(q,1,1,4,C.byref(u))==0 and u.value==0
 finally:destroy(q)
 print('PASS Stage547 actual shared-library strict claim ABI')
finally:destroy(w)
