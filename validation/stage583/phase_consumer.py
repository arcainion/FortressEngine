"""Stage583: phased construction dependency and partial-completion public ABI contract."""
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
provenance=bind('df_get_construction_provenance',I,P,I,I,I,C.POINTER(I),C.POINTER(I))
def prov(w,t):
 r=I(-1);u=I(-1);rc=provenance(w,t%24,(t//24)%24,t//576,C.byref(r),C.byref(u))
 return rc,r.value,u.value
sites=[2379,2383,2387,2391,2395,2429,2433,2437]
groups={1:[0,1],2:[2],3:[3,4],4:[5],5:[6],6:[7]}
ticks=0
w=create(C.byref(Config(24,24,8,8,42)));assert w
def admit(indices,priority,deps,expected=0):
 t=arr(*(sites[i] for i in indices));s=arr(*(sites[i]+1 for i in indices));k=arr(*(7+i for i in indices));d=arr(*deps) if deps else None
 ident=U(999);before=snap(w);n=jc(w)
 assert typed(w,priority,t,s,k,len(t),d,len(deps),C.byref(ident))==expected
 if expected:
  assert ident.value==999 and snap(w)==before and jc(w)==n
 else:
  assert ident.value>0
  if deps:
   b=arr(*([99]*len(deps)));assert members(w,ident.value,1,b,len(deps))==len(deps) and list(b)==sorted(deps)
 return ident.value
def unchanged(*calls):
 before=snap(w);n=jc(w)
 for f,id in calls:
  assert f(w,id)==-2,(f.__name__,id)
  assert snap(w)==before and jc(w)==n
def tick():
 global ticks
 assert step(w,1)==0 and audit(w)==0
 ticks+=1
def restored():
 cp=snap(w);q=load(C.create_string_buffer(cp),len(cp));assert q
 assert snap(q)==cp
 for id in groups:assert get(q,id)==get(w,id)
 return q
def draft(ids):
 for id in ids:
  assert get(w,id)[2:5]==[0,len(groups[id]),0]
  for i in groups[id]:assert prov(w,sites[i])==(1,7+i,0)
def run_phase(id,blocked,require_partial=False):
 count=len(groups[id]);partial=False
 for _ in range(1200):
  live=get(w,id)[4]
  draft(blocked)
  if live==count:break
  if live and not partial:
   assert live<count
   unchanged((complete,id),(cancel,id),*((activate,p) for p in blocked if not get(w,p)[6]))
   q=restored()
   try:
    tick();assert step(q,1)==0 and audit(q)==0 and snap(q)==snap(w)
   finally:destroy(q)
   partial=True
  else:tick()
 assert get(w,id)[4]==count,(id,ticks,get(w,id))
 assert partial or not require_partial
 assert get(w,id)[2]==1
 for i in groups[id]:
  status,recipe,uid=prov(w,sites[i]);assert status==2 and recipe==7+i and uid>0
 return partial
try:
 origin=snap(w);assert begin(w)==0
 for name in ["df_enable_populated_structural","df_enable_incremental_structural","df_enable_localized_structural","df_enable_structural_cooldown","df_enable_burial","df_enable_burial_survival","df_enable_rescue","df_enable_rescue_pathfinding","df_enable_concurrent_rescue","df_enable_persistent_rescue","df_enable_adaptive_rescue","df_enable_structural_evacuation","df_enable_structural_hauling","df_enable_structural_nutrition","df_enable_destructible_stockpiles","df_enable_dynamic_construction_staging","df_enable_resilient_logistics","df_enable_logistics_audit","df_enable_surface_navigation","df_enable_surface_gravity","df_enable_foundation_support","df_enable_support_graph","df_enable_structural_debris","df_enable_surface_debris","df_enable_debris_impact","df_enable_built_kit_provenance","df_enable_staircase_support","df_enable_unrestricted_hydrology","df_enable_flooded_debris_impact","df_enable_hydraulic_debris_burial","df_enable_extended_hydraulic_displacement","df_enable_emergency_access","df_enable_corridor_access","df_enable_general_access","df_enable_cost_aware_access","df_enable_persistent_access","df_enable_dynamic_access","df_enable_fair_access","df_enable_durable_access","df_enable_immediate_access","df_enable_managed_access","df_enable_cooled_access","df_enable_adaptive_access","df_enable_reactive_access","df_enable_precise_access","df_enable_vertical_access","df_enable_stacked_access","df_enable_mixed_level_access","df_enable_extended_approach","df_enable_complete_prefix_access","df_enable_indexed_prefix_access","df_enable_stair_reconstruction","df_enable_reconstruction_policy","df_enable_general_reconstruction"]:assert bind(name,I,P)(w)==0,name
 for name in ['df_enable_structural_history','df_enable_strict_repair_claims','df_enable_fair_construction_scheduling']:assert bind(name,I,P)(w)==0,name
 assert enable(w)==0
 # Two independent roots, a high-priority join, and a transitive tail.
 assert admit([1,0],10,[])==1
 assert admit([2],10,[])==2
 assert admit([4,3],250,[2,1])==3
 assert admit([5],255,[3])==4
 # Explicit cancellation policy: no implicit cascade and no new direct
 # dependency on a cancelled project. Release the blocked child explicitly.
 assert admit([6],1,[])==5 and admit([7],2,[5])==6
 assert cancel(w,5)==0 and get(w,5)[2]==3 and get(w,6)[2]==0 and get(w,6)[6]==0
 unchanged((activate,6),(complete,6))
 assert admit([6],1,[5],-2)==999
 assert cancel(w,6)==0 and get(w,6)[2]==3
 for i in [6,7]:assert prov(w,sites[i])==(0,0,0)
 assert get(w,1)[6]==1 and get(w,2)[6]==1 and get(w,3)[6]==0 and get(w,4)[6]==0
 unchanged((activate,2),(activate,3),(activate,4),(complete,1))
 for i in range(6):assert supply(w,4,1+i%4,1+i//4,4)==0
 for _ in range(12):tick();draft([1,2,3,4])
 assert activate(w,1)==0
 assert run_phase(1,[2,3,4],True)
 # Even 100% live physical members do not automatically complete a phase.
 unchanged((activate,3),(activate,4),(cancel,1))
 assert complete(w,1)==0 and get(w,3)[6]==0
 unchanged((activate,3))
 assert activate(w,2)==0
 run_phase(2,[3,4])
 unchanged((activate,3))
 assert complete(w,2)==0 and get(w,3)[6]==1
 assert activate(w,3)==0
 run_phase(3,[4])
 unchanged((activate,4))
 assert complete(w,3)==0 and get(w,4)[6]==1
 assert activate(w,4)==0
 run_phase(4,[])
 assert complete(w,4)==0 and audit(w)==0
 uids=[]
 for i in range(6):
  status,recipe,uid=prov(w,sites[i]);assert status==2 and recipe==7+i and uid>0;uids.append(uid)
 assert len(set(uids))==6
 final=snap(w);q=restored();destroy(q)
 assert struct.unpack_from('<I',final,4)[0]==173 and struct.unpack_from('<I',final,16)[0]==2
 n=jc(w);commands=(Command*n)();assert copy(w,commands,n)==n
 origin_buf=C.create_string_buffer(origin)
 q=replay(origin_buf,len(origin),commands,n,ticks);assert q
 try:assert snap(q)==final
 finally:destroy(q)
 # Same valid prefix, impossible lifecycle command or future dependency.
 for kind,old,new,new_kind in [(215,1,3,215),(215,1,1,216),(214,1,3,214)]:
  bad=(Command*n).from_buffer_copy(commands)
  index=next(i for i,c in enumerate(bad) if c.kind==kind and c.a==old)
  bad[index].kind=new_kind;bad[index].a=new
  q=replay(origin_buf,len(origin),bad,n,ticks)
  if q:destroy(q);raise AssertionError(('accepted corrupt phase command',kind,old,new))
 print('PASS Stage583 phased projects=4 distinct_kits=6 partial=PASS explicit_completion=PASS join=PASS priority_tie=PASS cancellation=PASS checkpoint_suffix=PASS replay=PASS malformed=3 tick='+str(ticks))
finally:destroy(w)
